// #include "libWad/Wad.h"

// int main() {
//     string path = "../P3_Files/sample1.wad";
//     Wad* wad = Wad::loadWad(path);
    

//    //writeToFile Test 1, creating and writing to a text file
//     std::string testPath = "/file.txt";

//     //testing file creation
//     cout << "=================================testing file creation============================" << endl;
    

//     wad->createFile(testPath);

//     cout << "ASSERT_TRUE(wad->isContent(testPath)); " << wad->isContent(testPath) << endl;
//     cout << "ASSERT_FALSE(wad->isDirectory(testPath)); " << wad->isDirectory(testPath) << endl;

//     std::vector<std::string> testVector;
//     int ret = wad->getDirectory("/", &testVector);
//     cout << "ASSERT_EQ(ret, 4); " << ret << endl;
//     cout << "ASSERT_EQ(testVector.size(), 4); " << testVector.size() << endl;

//     std::vector<std::string> expectedVector = {
//             "E1M0",
//             "Gl",
//             "mp.txt",
//             "file.txt"
//     };

//     cout << "ASSERT_EQ(expectedVector, testVector); "  << endl;
//     if(expectedVector ==  testVector) {
//         cout << "THEY FUCJIGN WOKRKKKFGK" << endl;
//     }
//     for (auto it : expectedVector) {
//         cout << it << endl;
//     }
//     wad->printTree();

//     cout << "=================================testing file writing============================" << endl;
//     //testing file writing
//     const char expectedFileContents[] = "Hello! This is a test to make sure I can write to files.\n";
//     int expectedSizeOfFile = 57;

//     ret = wad->writeToFile(testPath, expectedFileContents, expectedSizeOfFile);
//     cout << "ASSERT_EQ(ret, expectedSizeOfFile);" << ret << endl;
//     cout << "ASSERT_EQ(wad->getSize(testPath), expectedSizeOfFile);" << wad->getSize(testPath) << endl;

//     char buffer[100];
//     memset(buffer, 0, 100);
//     ret = wad->getContents(testPath, buffer, expectedSizeOfFile);
//     cout << "ASSERT_EQ(ret, expectedSizeOfFile); " << ret << endl;
//     wad->printTree();
          
//     //Reinstantiating object and rerunning tests
//     cout << "=================================Reinstantiating object and rerunning tests============================" << endl;
//     delete wad;
//     wad = Wad::loadWad(path);

    
//     cout << "ASSERT_EQ(wad->getSize(testPath), expectedSizeOfFile);" << wad->getSize(testPath) << endl;

//     memset(buffer, 0, 100);
//     ret = wad->getContents(testPath, buffer, expectedSizeOfFile);
//     cout << "ASSERT_EQ(ret, expectedSizeOfFile);" << ret << endl;
//     cout << "ASSERT_EQ(memcmp(buffer, expectedFileContents, expectedSizeOfFile), 0) "<< endl;
//     cout << "Expected string: " << expectedFileContents << endl;
//     cout << "Returned string: " << buffer << endl;  

//     wad->printTree();

//     //Attemping to write to the file again
//     cout << "=================================Attemping to write to the file again============================" << endl;

//     ret = wad->writeToFile(testPath, expectedFileContents, expectedSizeOfFile);
//     //path is technically valid, but the file already exists.
//     //function should return 0, to signify that the path is valid
//     //but the the write should still fail.
//     cout << "ASSERT_EQ(ret, 0) " << ret << endl;
//     cout << "ASSERT_EQ(wad->getSize(testPath), expectedSizeOfFile); " << wad->getSize(testPath) << endl;

//     memset(buffer, 0, 100);
//     ret = wad->getContents(testPath, buffer, expectedSizeOfFile);
//     cout << "ASSERT_EQ(ret, expectedSizeOfFile);" << ret << endl;
//     cout << "ASSERT_EQ(memcmp(buffer, expectedFileContents, expectedSizeOfFile), 0) "<< endl;
//     cout << "Expected string: " << expectedFileContents << endl;
//     cout << "Returned string: " << buffer << endl;  
//     wad->printTree();

//     delete wad;
//     return 0;
// }.


#include "libWad/Wad.h"

int main() {
    string path = "../P3_Files/sample1.wad";
    Wad* wad = Wad::loadWad(path);
    // wad->printTree();
    // wad->printPathMap();

    
    //getContents Test 1, reading full text file
    std::string testPath = "/E1M0/01.txt";
    char expectedString[] = "He loves to sing\n";
    char buffer[1024];
    memset(buffer, 0, 1024);

    int sizeOfFile = wad->getSize(testPath);
    cout << "sizeOfFile: " << sizeOfFile << endl;
    // ASSERT_EQ(sizeOfFile, 17);

    int retValue = wad->getContents(testPath, buffer, sizeOfFile);
    cout << "retValue: " << retValue << endl;
    // ASSERT_EQ(retValue, sizeOfFile);

    // ASSERT_EQ(memcmp(expectedString, buffer, sizeOfFile), 0)
    cout << "Expected string: " << expectedString << endl;
    cout << "Returned string: " << buffer << endl;

    delete wad;
    return 0;
}



