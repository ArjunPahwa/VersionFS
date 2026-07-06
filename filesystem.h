#ifndef FILESYSTEM_H
#define FILESYSTEM_H
#define FILESYSTEM_IMAGE "/home/arjun/Desktop/Course/os/b/project/filesystem.img"
#include <stdio.h>

#define MAX_INODES 1000

typedef struct{
    char name[50];
    int size;
} Metadata;

typedef struct{
    Metadata meta;
    char content[1024];
    int inodeNumber;
} File;

typedef enum{
    INODE_FILE,
    INODE_DIRECTORY
} inodeType;

typedef struct{
    int inodeNumber;
    inodeType type;
    int size;
    int inUse;
} Inode;

typedef struct{
    char name[50];
    int inodeNumber;
} DirectoryEntry;

typedef struct Directory{
    char name[50];

    File *files[100];
    struct Directory *subdirectories[100];
    struct Directory *parent;

    int fileCount;
    int directoryCount;

    DirectoryEntry entries[200];
    int entryCount;

    int inodeNumber;

} Directory;


extern Inode inodeTable[MAX_INODES];
extern Directory root;
extern Directory *currentDirectory;

void splitPath(const char *path, char *parentPath, char *name);

void initializeFileSystem(void);

Directory *findDirectoryByPath(Directory *root, const char *path);

int allocateInode(inodeType type);
void freeInode(int inodeNumber);


int deleteEntry(Directory *dir, char name[]);
DirectoryEntry *findEntry(Directory *dir, char name[]);


File *findFile(Directory *dir, char name[]);
File *findFileByInode(Directory *dir, int inodeNumber);

void createFile(Directory *dir, char name[]);
int writeFile(Directory *dir, char name[], char content[]);
void readFile(Directory *dir, char name[]);
int deleteFile(Directory *dir, char name[]);

/* Directories */

Directory *findDirectory(Directory *parent, char name[]);
Directory *findDirectoryByInode(Directory *parent, int inode);
Directory *changeDirectory(Directory *current, char name[]);

int createDirectory(Directory *parent, char name[]);
int deleteDirectory(Directory *current, char name[]);
int deleteDirectoryRecursive(Directory *current, char name[]);



void printDirectory(Directory *dir);
void printTree(Directory *dir, int depth);
void printWorkingDirectory(Directory *current);


void saveDirectory(Directory *dir, FILE *file);
void saveFileSystem(Directory *root);

void loadDirectory(Directory *dir, FILE *file);
void loadFileSystem(Directory *root);

#endif