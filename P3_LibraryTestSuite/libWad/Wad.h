// Goal: Create a class that can interpret, read, and write WAD files

#include <iostream>
#include <cstdlib>
#include <string>
#include <cstdint>
#include <vector>
#include <stack>
#include <cstring>
#include <cctype>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <bits/stdc++.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
// #include <filesystem>

using namespace std;
//      - need to create n-ary tree to figure out how to organize the file system in memory
//          - flattened tree is a list of descriptors(must convert to actual tree)
//              - dfs algorithm to keep track of directory desting (stack or recursion)
//          - 
//      - create a struct or class for descriptor 
//      - Header: 
//              - Magic(file type - 4 character ascii string),
//              - # of descriptors(num value), 
//              - descriptor offset(num value)
//          - each is 4 bytes
//      - Lump Data: contains contents of the file
//             - varies in size
//             - not read into memory until necessary
//             - ignore all lump data in loadWad until accessing data is necessary in writeToFile and getContents
//      - Descriptors: Element Offset(4 bytes - location of lump data), 
//                   Element Length(4 bytes - size of the file), 
//                   Name in ASCII (8 bytes - name of file(including file extension) max length is 8 characters)

struct WadHeader { // 12 bytes total
    char fileType[4]; // file type, in ascii
    int numOfDescriptors;
    int descriptorOffset;
};

struct Descriptor { //16 bytes totla
    int offset;
    int length;
    char name[8]; // must free this // name
    // a way to store other files if given a descriptor is a directory

    // Descriptor(int offset_i, int length_i, char name_i[9]) {
    //     this->offset = offset_i;
    //     this->length = length_i;
    //     memcpy(this->name, name_i, 9);
    //     this->name[8] = '\0';
    // }
};

struct treeNode {
    // addign pointers to memory for directories start/end
    Descriptor descriptor;
    bool isFolder;
    bool isRoot; // maybe seperate into isMapMarker, isNamespace, isFile
    char name[8];  // might have to change it to a char array
    // store references to points in your  treenode
    

    vector<treeNode*> children;
    treeNode* parent;
    
    treeNode (Descriptor descriptor_i, bool isRoot, bool isFolder_i, const char* name_i, treeNode* parent_i) {
        this->descriptor = descriptor_i;
        this->isFolder = isFolder_i;
        memcpy(this->name, name_i, 9);
        this->name[8] = '\0';
        this->parent = parent_i;
    }

    // destructor?
};

class Wad {
    int fd;
    WadHeader header;
    vector<Descriptor> descriptors;
    string pathToWad;
    // uintmax_t fileSize = 0;


    treeNode* root = nullptr;
    unordered_map<string, treeNode*> pathMap; 
    // unordered_map<string, Descriptor> pathMap;

    Wad(const string &path);
    treeNode* insertNode(treeNode* parent_i, Descriptor descriptor_i, bool isRoot_i, bool isFolder_i, const char* name_i);
    treeNode* createTree(vector<Descriptor> descriptors_i);
    int isFolder(char name[9]);
    treeNode* searchTree(const string &path); // might be 9 to account for the null terminator; MIGHT NOT NEED
    void createPathMap(treeNode* node, string path);
    void createSpace();
    void printTreeRecursive(treeNode* node, int depth);
    string removeLastSlash(string path);
    // ~Wad();
    

    public:
    // take these out of here
        void callCreatePathMap();
        void printPathMap();
        void printTree();



    // these are the original good functions
        static Wad* loadWad(const string &path);
        string getMagic();
        bool isContent(const string &path);
        bool isDirectory(const string &path);
        int getSize(const string &path);
        int getContents(const string &path, char *buffer, int length, int offset = 0);
        int getDirectory(const string &path, vector<string> *directory);
        void createDirectory(const string &path);
        void createFile(const string &path); 
        int writeToFile(const string &path, const char *buffer, int length, int offset = 0); // chnaging lump data
};