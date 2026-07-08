#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filesystem.h"
#include "versioning.h"

int main(int argc, char *argv[])
{
    initializeFileSystem();

    if (argc < 2){
        printf("Usage:\n");
        printf("  versionfsctl commit \"message\"\n");
        printf("  versionfsctl history\n");
        printf("  versionfsctl checkout <id>\n");
        printf("  versionfsctl delete <id>\n");
        return 1;
    }

    if (strcmp(argv[1], "commit") == 0){
        if (argc < 3){
            printf("Please provide a commit message.\n");
            return 1;
        }

        commitFileSystem(argv[2]);
    }
    else if (strcmp(argv[1], "history") == 0){
        showHistory();
    }
    else if (strcmp(argv[1], "checkout") == 0){
        
        if (argc < 3){
            printf("Please provide a commit ID.\n");
            return 1;
        }

        checkoutCommit(atoi(argv[2]));
    }else if (strcmp(argv[1], "delete") == 0){
        if (argc < 3)
        {
            printf("Please provide a commit ID.\n");
            return 1;
        }

        deleteCommit(atoi(argv[2]));
    }
    else{
        printf("Unknown command.\n");
    }

    return 0;
}