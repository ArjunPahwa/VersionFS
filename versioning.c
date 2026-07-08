#include "versioning.h"
#include "filesystem.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>
#include <time.h>

#define COMMIT_DIRECTORY "commits"
#define COMMIT_DATABASE "commits/commits.dat"

static int copyFile(const char *source, const char *destination)
{
    FILE *src = fopen(source, "rb");

    if(src == NULL){
        return -1;
    }

    FILE *dst = fopen(destination, "wb");

    if(dst == NULL){
        fclose(src);
        return -1;
    }

    char buffer[4096];

    size_t bytesRead;

    while((bytesRead = fread(buffer,1,sizeof(buffer),src)) > 0){ //NOT ai comment when bufferSize==0 then we exit loop meaning theres nothing left in the file
        fwrite(buffer,1,bytesRead,dst);
    }

    fclose(src);
    fclose(dst);

    return 0;
}

static int getNextCommitID(void)
{
    FILE *file = fopen(COMMIT_DATABASE,"rb");

    if(file == NULL){
        return 1;
    }

    Commit commit;

    int id = 1;

    while(fread(&commit,sizeof(Commit),1,file) == 1){
        id = commit.id + 1;
    }

    fclose(file);

    return id;
}

int commitFileSystem(const char *message)
{
    mkdir(COMMIT_DIRECTORY, 0755); //NOT AI COMMENT need for directory permisisons owner can read write and execute everyone else just reads and executes

    saveFileSystem(&root);

    int commitID = getNextCommitID();

    char snapshotPath[256];

    sprintf(snapshotPath,
            "%s/commit_%d.img",
            COMMIT_DIRECTORY,
            commitID);

    if(copyFile(FILESYSTEM_IMAGE, snapshotPath) == -1){
        return -1;
    }

    FILE *database = fopen(COMMIT_DATABASE, "ab");

    if(database == NULL)
    {
        return -1;
    }

    Commit commit;

    commit.id = commitID;

    strncpy(commit.message,
            message,
            sizeof(commit.message)-1);

    commit.message[sizeof(commit.message)-1] = '\0'; //NOT AI COMMENT force null terminator to make sure file ends properly

    commit.timestamp = time(NULL);

    fwrite(&commit,
           sizeof(Commit),
           1,
           database);

    fclose(database);

    printf("Commit %d created successfully.\n", commitID);

    return 0;
}


int showHistory(void)
{
    FILE *database = fopen(COMMIT_DATABASE, "rb");

    if(database == NULL){
        printf("No commits found.\n");
        return -1;
    }

    Commit commit;

    while(fread(&commit, sizeof(Commit), 1, database) == 1){
        printf("----------------------------------\n");
        printf("Commit ID : %d\n", commit.id);
        printf("Message   : %s\n", commit.message);
        printf("Time      : %s", ctime(&commit.timestamp));
    }

    fclose(database);

    return 0;
}

int checkoutCommit(int id)
{
    char snapshotPath[256];

    sprintf(snapshotPath,"%s/commit_%d.img",COMMIT_DIRECTORY,id);

    FILE *snapshot = fopen(snapshotPath, "rb");

    if(snapshot == NULL){
        printf("Commit %d does not exist.\n", id);
        return -1;
    }

    fclose(snapshot);

    if(copyFile(snapshotPath, FILESYSTEM_IMAGE) == -1){
        return -1;
    }

    initializeFileSystem();

    printf("Restored commit %d successfully.\n", id);

    return 0;
}

int deleteCommit(int id)
{
    char snapshotPath[256];

    sprintf(snapshotPath,"%s/commit_%d.img",COMMIT_DIRECTORY,id);


    FILE *snapshot = fopen(snapshotPath, "rb");

    if (snapshot == NULL){
        printf("Commit %d does not exist.\n", id);
        return -1;
    }

    fclose(snapshot);


    if (remove(snapshotPath) != 0){
        printf("Failed to delete snapshot.\n");
        return -1;
    }

    FILE *database = fopen(COMMIT_DATABASE, "rb");

    if (database == NULL){
        return -1;
    }

    FILE *temp = fopen("commits/temp.dat", "wb");

    if (temp == NULL){
        fclose(database);
        return -1;
    }

    Commit commit;

    while (fread(&commit, sizeof(Commit), 1, database) == 1){
        if (commit.id != id){
            fwrite(&commit,
                   sizeof(Commit),
                   1,
                   temp);
        }
    }

    fclose(database);
    fclose(temp);

    remove(COMMIT_DATABASE);

    rename("commits/temp.dat", COMMIT_DATABASE);

    printf("Commit %d deleted successfully.\n", id);

    return 0;
}