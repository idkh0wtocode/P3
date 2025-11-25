#include "Wad.h"

// private
Wad::Wad(const string &path){
    // open the file
    pathToWad = path;
    fd = open(path.c_str(), O_RDWR);
    if (fd == -1){
        cout << "File not opened" << endl;
        return;
    }
    
    read(fd, header.fileType, 4);
    read(fd, &header.numOfDescriptors, sizeof(int));
    read(fd, &header.descriptorOffset, sizeof(int));

    // read the descriptors
    off_t start = lseek(fd, header.descriptorOffset, SEEK_SET);
    descriptors.clear(); 

     
    // +1 byte for null terminatro memset memcpy
    for (int i = 0; i < header.numOfDescriptors; i++) {
        Descriptor descriptor;

        read(fd, &descriptor.offset, 4);
        cout << descriptor.offset << endl;
    
        read(fd, &descriptor.length, 4);
        char nameBuffer[8];
        read(fd, nameBuffer, 8);

        char safeName[9];
        memcpy(safeName, nameBuffer, 8); // Copy the 8 characters
        safeName[8] = '\0';              // Add the null terminator
        
        // And copy the original 8 bytes into your struct
        memcpy(descriptor.name, safeName, 8);

        descriptors.push_back(descriptor);
        printf("DEBUG [%d]: Name: %-8s | Offset: %-10d | Length: %d\n", 
           i, descriptor.name, descriptor.offset, descriptor.length);
        
    }
    int closed = close(fd);

    root = createTree(descriptors); // create the tree of descriptors


    for ( auto& desc : descriptors) {
        cout << "Node name: " << desc.name << endl;
        cout << "Desc. Length: " << desc.length << endl;
        cout << "Desc. Offset: " << desc.offset << endl;
    }


    callCreatePathMap();
    for (const auto& pair : pathMap) {
        treeNode* node = pathMap[pair.first];
        cout << "Node name: " << node->name << endl;
        cout << "Desc. Length: " << node->descriptor.length << endl;
        cout << "Descriptor Name: " << node->descriptor.name << endl;
        cout << "Desc. Offset: " << node->descriptor.offset << endl;
    }
    cout << "==========================================" << endl;
    cout << "header.fileType" << header.fileType << endl;
    cout << "header.numOfDescriptors" << header.numOfDescriptors << endl;
    cout << "header.descriptorOffset" << header.descriptorOffset << endl;
    
}

treeNode* Wad::createTree(vector<Descriptor> descriptors_i) { // should return a pointer to the root of the tree
    // call destructor or clear 
    int directoryType;
    Descriptor rootDesc = {0, 0, ""};
    root = new treeNode(rootDesc, true, true, "", nullptr); // change this to an empty string
    
    stack<treeNode*> folderStack;
    
    folderStack.push(root);
    int mapMarkerElements = 0;

    for (int i = 0; i < descriptors_i.size(); i++) {
        // logic for if it is a folder and what type
        Descriptor& descriptor = descriptors_i[i];
        directoryType = isFolder(descriptor.name);

        
        treeNode* parent = folderStack.top();
        // cout << descriptor.name << " " << directoryType <<  endl;
        

        if (mapMarkerElements > 0) {
            treeNode* newFile = insertNode(parent, descriptor, false, false, descriptor.name);
            mapMarkerElements--;
            // cout << "Adding " << descriptor.name << endl;

            if (mapMarkerElements == 0) {
                folderStack.pop();
                // cout << "Added all map marker files" << endl;
            }
            continue;
        }

        if (directoryType == 2){
            // cout << "Adding " << descriptor.name << endl;
            mapMarkerElements = 10;
            treeNode* newMapDir = insertNode(parent, descriptor, false, true, descriptor.name);
            folderStack.push(newMapDir);
            // cout << "Adding " << descriptor.name << " as a map marker." << endl;
        } else if (directoryType == 1){
            char cleanName[8];
            int len = strlen(descriptor.name);
            int nameLen = len - 6; // remove _START
            strncpy(cleanName, descriptor.name, nameLen);
            cleanName[nameLen] = '\0';

            treeNode* newDir = insertNode(parent, descriptor, false, true, cleanName);
            folderStack.push(newDir);
            // cout << "Adding " << descriptor.name << " as a namepace dir as " << cleanName << endl;
        } else if(directoryType == -1) {
            if (folderStack.size() > 1) {
                folderStack.pop();
            }
            // cout << "Completing " << descriptor.name << endl;
        } else {
            treeNode* newFile = insertNode(parent, descriptor, false, false, descriptor.name);
            // cout << "Adding " << descriptor.name << endl;
        }
    }
    return root;
}

int Wad::isFolder(char name[8]) {
    int len = strlen(name);    

    // detects map marker
    if (len == 4 && name[0] == 'E' && isdigit(name[1]) && name[2] == 'M' && isdigit(name[3])) {
        return 2;
    }
    // detects beginning/end of namespace directory
    if (len >= 6 && strcmp(name + len - 6, "_START") == 0) {
        return 1;
    }
    if (len >= 4 && strcmp(name + len - 4, "_END") == 0) {
        return -1;
    }

    return 0; // not a folder
}

treeNode* Wad::insertNode(treeNode* parent_i, Descriptor descriptor_i, bool isRoot_i, bool isFolder_i, const char* name_i) {//char name_i[9]) {
    treeNode* newNode = new treeNode(descriptor_i, isRoot_i, isFolder_i, name_i, parent_i);
    if (parent_i) {
        parent_i->children.push_back(newNode); 
    }
    return newNode;
}

treeNode* Wad::searchTree(const string &path) {
    // 1. Handle root case "/"
    // if (root->name == "/") {
    //     continue;
    // }
    // 2. Parse the path string into tokens (e.g., "F", "F1", "file.txt")
    vector<string> parsedPath;
    size_t pos = 0;
    string pathCopy = path;
    string pathPart;
    string delimiter = "/";
    while ((pos = pathCopy.find(delimiter)) != string::npos) {
        pathPart = pathCopy.substr(0, pos);
        parsedPath.push_back(pathPart);
        pathCopy.erase(0, pos + delimiter.length());
    }
    parsedPath.push_back(pathCopy);
    
    // 3. Start at your root node
    treeNode* node = root;
    
    // 4. For each token:
    //      Iterate through the current node's children.
    //      If a child matches the token name, move down to that child.
    //      If no child matches, return nullptr (path doesn't exist).
    for (int i = 0; i < parsedPath.size(); i++) {
        if (node->children[i]->name == parsedPath[i]){
            node = node->children[i];
            continue;
        } else {
            return nullptr;
        }
    }
    
    // 5. If you finish all tokens successfully, return the current node.
    return node;
}

void Wad::createPathMap(treeNode* node, string path) {
    if (node == nullptr) {
        // pathMap[path] = node;
        return;
    }
    pathMap[path] = node;

    for (treeNode* child : node->children) {
        string newPath = path + "/" + child->name;
        createPathMap(child, newPath);
    }
}

void Wad::callCreatePathMap() {
    createPathMap(root, root->name);
}

void Wad::printPathMap(){
    for (const auto& pair : pathMap) {
        std::cout << pair.first << ": " << pair.second->name << std::endl;
    }
}

void Wad::createSpace() {
    
    return;
}

void Wad::printTreeRecursive(treeNode* node, int depth) {
    if (node == nullptr) {
        return;
    }

    // Print indentation for the current depth
    for (int i = 0; i < depth; ++i) {
        cout << "    ";
    }

    // Print the name of the current node
    cout << node->name << (node->isFolder ? " (DIR)" : "") << endl;

    // Recursively call for each child, increasing the depth
    for (treeNode* child : node->children) {
        printTreeRecursive(child, depth + 1);
    }
}

string Wad::removeLastSlash(string path) {
    
    string copyPath = path;
    string newPath = "";
    string delimiter = "/";
    int position = copyPath.find_last_of(delimiter);
    newPath = copyPath.substr(0, position);

    return newPath;
}
// Wad::~Wad() {
//     if (this->fd != -1) {
//         close(this->fd);
//     }
// }

// public
void Wad::printTree() {
    if (root != nullptr) {
        printTreeRecursive(root, 0);
    }
}

Wad* Wad::loadWad(const string &path){
    return new Wad(path); // return the Wad object
}

string Wad::getMagic() {
    return string(header.fileType, 4);    
}

bool Wad::isContent(const string &path) {
    auto it = pathMap.find(path);
    
    if (path == "/"){
        return false;
    } else if (path == "") {
        return false;
    }
    if (it == pathMap.end()) {
        return false;
    }
    treeNode* node = pathMap[path];
    if (node && node->isFolder){
        return false;
    }
    return true;
}

bool Wad::isDirectory(const string &path){
    if(path == "/") {
        return true;
    }
    string pathCopy = path;
    string pathPart;
    string delimiter = "/";
    int lastSlashPosition = pathCopy.find_last_of(delimiter);
    if (lastSlashPosition == pathCopy.length() - 1) {
        pathCopy = removeLastSlash(pathCopy);
    }

    auto it = pathMap.find(pathCopy);

    
    if (pathCopy == "/"){
        return true;
    } else if (pathCopy == "") {
        return false;
    }
    if (it == pathMap.end()) {
        return false;
    }
    treeNode* node = pathMap[pathCopy];
    if (node && node->isFolder){
        return true;
    }
    return false;
}

int Wad::getSize(const string &path){
    // returns size of the file at path
    if (!isContent(path) || isDirectory(path)) {
        return -1;
    }

    treeNode* node = pathMap[path];
    if (node) {
        return node->descriptor.length;
    }


    return -1; // or size
}

int Wad::getContents(const string &path, char *buffer, int length, int offset){
    if (!isContent(path)) {
        return -1; 
    }

    for (const auto& pair : pathMap) {
        treeNode* node = pathMap[pair.first];
        cout << "Node name: " << node->name << endl;
        cout << "Desc. Length: " << node->descriptor.length << endl;
        cout << "Descriptor Name: " << node->descriptor.name << endl;
        cout << "Desc. Offset: " << node->descriptor.offset << endl;
    }

    // have if conditions for valid inputs
    treeNode* node = pathMap[path];
    
    cout << "Node name: " << node->name << endl;
    cout << "Desc. Length: " << node->descriptor.length << endl;
    cout << "Descriptor Name: " << node->descriptor.name << endl;
    cout << "Desc. Offset: " << node->descriptor.offset << endl;

    // calculate offset, the descriptors offset that leads to its lump data + the added offset
    int offsetTotal = node->descriptor.offset + offset;
    // cout << offsetTotal << endl;
    // if (offset >= node->descriptor.offset) {
    //     close(fd);
    //     return 0;
    // }
    int availableBytes = node->descriptor.length - offset;
    int bytesToRead = std::min(length, availableBytes);

    if (length > node->descriptor.length) {
        length = node->descriptor.length - offset;
    }
    // go into the wad file
    fd = open(pathToWad.c_str(), O_RDONLY); // you don't open the given path, open the wadfile 
    // find the offset location
    off_t start = lseek(fd, offsetTotal, SEEK_SET);
    // read the file for the specified length into the buffer
    int bytesRead = read(fd, buffer, length);
    int closed = close(fd);
    return bytesRead;
}

int Wad::getDirectory(const string &path, vector<string> *directory){
    if (path.empty()) {
        return -1;
    }
    

    int position = 0;
    string copyPath = path;

    string delimiter = "/";
    position = copyPath.find_last_of(delimiter);
    
    if (position == (copyPath.size() - 1)) {
        copyPath = copyPath.substr(0, copyPath.size() - 1);
    }

    if(copyPath == "") {
        treeNode* dir = pathMap[copyPath];
        
        cout << (dir->children).size() << endl;

        int counter = -1;
        for (int i = 0; i < dir->children.size(); i++) {
            directory->push_back((dir->children[i]->name));
            counter = i;
        }
    
        return directory->size();
    } else if (!isDirectory(copyPath) or isContent(copyPath)) {
        cout << "Is not a directory or is content" << endl;
        return -1;
    }


    treeNode* dir = pathMap[copyPath];

    for (int i = 0; i < dir->children.size(); i++) {
        directory->push_back((dir->children[i]->name));
    }
    
    return directory->size(); // or can return counter
}

void Wad::createDirectory(const string &path) {
    // parse path into tokens
    // size_t pos = 0;
    string pathCopy = path;

    

    // string pathPart;
    string delimiter = "/";
    int lastSlashPosition = pathCopy.find_last_of(delimiter);
    if (lastSlashPosition == pathCopy.length() - 1) {
        pathCopy = removeLastSlash(pathCopy);
    }
    lastSlashPosition = pathCopy.find_last_of(delimiter);
    string parentPath = pathCopy.substr(0, lastSlashPosition); // gets parent path of parent directory

    auto it = pathMap.find(parentPath);

    if  (it == pathMap.end()) {
        return;
    }

    treeNode* parentDir = pathMap[parentPath]; // gets treenode of parent directory
    string newDir = pathCopy.substr(lastSlashPosition + 1, pathCopy.size()); // gets name of directory to be added

    if (newDir.length() > 2) {
        return;
    }
    
     

    // if check for parent dir to make sure it's a folder
    if(!parentDir->isFolder) {
        return;
    }
    if (isFolder(parentDir->name) == 2) {
        return;
    }

    // open wad file
    fd = open(pathToWad.c_str(), O_RDWR);

    // Find the correct position
    int offset = header.descriptorOffset; 

    // goes to descriptors section
    off_t start = lseek(fd, offset, SEEK_SET);
    char name[9];
    int count = snprintf(name, sizeof(name), "%s_END", parentDir->name); // gets last end before
    // name[8] = '\0';

    int counter = 0;
    if (string(parentDir->name).empty()) {
        // cout << "Descriptor name: " << descriptors[i].name << endl;
        offset = header.descriptorOffset + (descriptors.size() * 16);
        counter = descriptors.size();
    }
    cout << counter << endl;
    for (int i = 0 ; i < descriptors.size(); i++) {
        if (strcmp(descriptors[i].name, name) == 0) {

            offset = header.descriptorOffset + (i * 16);
            counter = i;
            break;
        }
    }
    
    int remainingDescriptors = descriptors.size() - counter;
    int remainingBytes = remainingDescriptors * 16;

    start = lseek(fd, offset, SEEK_SET); // goes to offset of ending namespace directory

    // reads all of the remaining bytes after the insertion to a buffer
    vector<char> remainingBytesBuffer(remainingBytes);
    int bytesRead = read(fd, remainingBytesBuffer.data(), remainingBytes);
    // reset offset to be back to where we need to insert.
    start = lseek(fd, offset, SEEK_SET);

    // ensure the new start and end decsciptors are added.
    Descriptor startDesc; 
    memset(startDesc.name, 0, 9);
    startDesc.offset = 0;
    startDesc.length = 0;
    string startName = newDir + "_START";
    strncpy(startDesc.name, startName.c_str(), 8);

    Descriptor endDesc;
    memset(endDesc.name, 0, 9);
    endDesc.offset = 0;
    endDesc.length = 0;
    string endName = newDir + "_END";
    strncpy(endDesc.name, endName.c_str(), 8);

    // write the start and the end descriptor to the wad file of the new directory
    write(fd, &startDesc.offset, 4);
    write(fd, &startDesc.length, 4);
    write(fd, startDesc.name, 8);

    write(fd, &endDesc.offset, 4);
    write(fd, &endDesc.length, 4);
    write(fd, endDesc.name, 8);

    // write the remaining descriptors that we saved
    write(fd, remainingBytesBuffer.data(), remainingBytes);


    // write to wad file to update header.numOfDescriptors
    header.numOfDescriptors += 2;
    lseek(fd, 4, SEEK_SET);
    write(fd, &header.numOfDescriptors, sizeof(int));

    // now adding the new vectors
    descriptors.insert(descriptors.begin() + counter, startDesc);
    descriptors.insert(descriptors.begin() + counter + 1, endDesc);


    // create the tree with the new descriptors added
    root = createTree(descriptors);
    callCreatePathMap();
    
    // once file is added, updae the header
    close(fd);
    
    return;
}

// helper function to to create space for descriptors in create file adn create directory
void Wad::createFile(const string &path){    
    // parse path into tokens
    vector<string> parsedPath;
    size_t pos = 0;
    string pathCopy = path;
    string pathPart;
    string delimiter = "/";
    int lastSlashPosition = pathCopy.find_last_of(delimiter);
    string parentPath = pathCopy.substr(0, lastSlashPosition); // gets parent path of parent directory
    auto it = pathMap.find(parentPath);
    if (it == pathMap.end()) {
        return;
    }
    treeNode* parentDir = pathMap[parentPath]; // gets treenode of parent directory
    string newFile = pathCopy.substr(lastSlashPosition + 1, pathCopy.size()); // gets name of directory to be added

    if (newFile.length() > 8) {
        return;
    }

    const char* newFileConstChar = newFile.c_str();
    char newFileChar[newFile.length() + 1]; 
    strcpy(newFileChar, newFileConstChar);
    if (isFolder(newFileChar) == 2) {
        return;
    }
    // parses entire path
    while ((pos = pathCopy.find(delimiter)) != string::npos) {
        pathPart = pathCopy.substr(0, pos);
        parsedPath.push_back(pathPart);
        pathCopy.erase(0, pos + delimiter.length());
    }
    parsedPath.push_back(pathCopy);

    // if check for parent dir to make sure it's a folder
    if(!parentDir->isFolder) {
        return;
    }

    // open wad file
    fd = open(pathToWad.c_str(), O_RDWR);

    // Find the correct position
    int offset = header.descriptorOffset; 

    // goes to descriptors section
    off_t start = lseek(fd, offset, SEEK_SET);
    // copies name of parent directory's end name to name variable
    char name[9];
    int count = snprintf(name, sizeof(name), "%s_END", parentDir->name);
    // name[8] = '\0';

    // compares name of parent directory to a descriptors name to see if it's the correct end directory
    int counter = 0;
    if (string(parentDir->name).empty()) {
        // cout << "Descriptor name: " << descriptors[i].name << endl;
        offset = header.descriptorOffset + (descriptors.size() * 16);
        counter = descriptors.size();
    }
    for (int i = 0 ; i < descriptors.size(); i++) {
        if (strcmp(descriptors[i].name, name) == 0){
            offset = header.descriptorOffset + (i * 16);
            counter = i;
            break;
        }
    }
    
    int remainingDescriptors = descriptors.size() - counter;
    int remainingBytes = remainingDescriptors * 16;

    start = lseek(fd, offset, SEEK_SET); // goes to offset of ending namespace directory

    // reads all of the remaining bytes after the insertion to a buffer
    vector<char> remainingBytesBuffer(remainingBytes);
    int bytesRead = read(fd, remainingBytesBuffer.data(), remainingBytes);
    // reset offset to be back to where we need to insert.
    start = lseek(fd, offset, SEEK_SET);

    // ensure the new start and end decsciptors are added.
    Descriptor newFileDesc; 
    memset(newFileDesc.name, 0, 9);
    newFileDesc.offset = 0;
    newFileDesc.length = 0;
    strncpy(newFileDesc.name, newFile.c_str(), 8);

    // write the start and the end descriptor to the wad file of the new directory
    write(fd, &newFileDesc.offset, 4);
    write(fd, &newFileDesc.length, 4);
    write(fd, newFileDesc.name, 8);


    // write the remaining descriptors that we saved
    write(fd, remainingBytesBuffer.data(), remainingBytes);

    // write to wad file to update header.numOfDescriptors
    header.numOfDescriptors += 1;
    lseek(fd, 4, SEEK_SET);
    write(fd, &header.numOfDescriptors, sizeof(int));

    // remake the descriptors vecotr, now adding teh new vectors
    descriptors.insert(descriptors.begin() + counter, newFileDesc);

    // create the tree with the new descriptors added
    root = createTree(descriptors);
    callCreatePathMap();
    
    close(fd);
    return;
}

int Wad::writeToFile(const string &path, const char *buffer, int length, int offset) {
    treeNode* file = pathMap[path];

    // if the file is not valid return -1
    if (!file || file->isFolder) {
        return -1;
    }

    // if the length or offset are not 0 (basically meaning if the file is alread written to), return 0
    if(!file->descriptor.length == 0 or !file->descriptor.offset == 0) {
        return 0;
    }

    // open wad file
    fd = open(pathToWad.c_str(), O_RDWR);
    int descOffset = header.descriptorOffset;

    // calcualtes the total number of descriptors bytes we need to read/store
    int totalDescBytes = descriptors.size() * 16;
    // reads all of the descriptor bytes after the insertion to a buffer
    vector<char> descBytesBuffer(totalDescBytes);
    lseek(fd, descOffset, SEEK_SET);
    int descBytesRead = read(fd, descBytesBuffer.data(), totalDescBytes);
    
    // must write the below two variables to the file
    file->descriptor.offset = descOffset; // set the files offset
    file->descriptor.length = length; // set the files length

    cout << "file->name " << file->name << endl;     
 
    for (int i = 0 ; i < descriptors.size(); i++) {
        if (strcmp(descriptors[i].name, file->name) == 0){
            cout << "Found: " << descriptors[i].name << endl;
            descriptors[i].offset = descOffset;
            descriptors[i].length = length;
            cout << "offset: " << descriptors[i].offset << endl;
            cout << "length: " << descriptors[i].length << endl;
            break;
        }
    }
    header.descriptorOffset += length;

    // goes to descriptors section
    off_t start = lseek(fd, descOffset, SEEK_SET);
    // write the actual given infromation to the file
    write(fd, buffer, length); 
    cout << "sizeof(Descriptor) is: " << sizeof(Descriptor) << endl;

    // lseek(fd, newDescOffset, SEEK_SET);
    for (int i = 0; i < descriptors.size(); i++) {
        Descriptor desc = descriptors[i];
        
        
        write(fd, &desc.offset, sizeof(int));
        write(fd, &desc.length, sizeof(int));
        write(fd, desc.name, sizeof(desc.name));
    }

    // write to wad file to update header.descriptorOffset
    lseek(fd, 4, SEEK_SET);
    write(fd, &header.numOfDescriptors, sizeof(int));
    write(fd, &header.descriptorOffset, sizeof(int));
    cout << "header.fileType " << header.fileType << endl;
    cout << "header.numOfDescriptors " << header.numOfDescriptors << endl;
    cout << "header.descriptorOffset " << header.descriptorOffset << endl;
    
    close(fd);
    return length;
}