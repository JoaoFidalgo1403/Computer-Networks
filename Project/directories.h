// directories.h

#ifndef DIRECTORIES_H  // Include guards to prevent multiple inclusion
#define DIRECTORIES_H 1



// Function declaration
int CreateLogin(char *UID);
int EraseLogin(char *UID);

int CreateAUCTIONDir(int AID);
int CheckAssetFile(char *fname);
#endif