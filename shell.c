#include "filesystem.h"
#include <string.h>


int main(){


    Directory root={0};
    strcpy(root.name,"/");
    root.parent=NULL;
    root.fileCount=0;
    root.directoryCount=0;
    root.entryCount=0;

    Directory *currentDirectory=&root;
    char entry[100];
    FILE *file = fopen("filesystem.img", "r");

    if (file == NULL) {
        root.inodeNumber = allocateInode(INODE_DIRECTORY);
        if(root.inodeNumber==-1){
            printf("Failed to allocated root inode\n");
            return 1;
        }
    } else {
        fclose(file);
        loadFileSystem(&root);
    }
    
    
    while (1)
    {
        if(currentDirectory==&root){
            printf("VersionFS>~$: ");
        }else{
            printf("VersionFS>~%s$: ",currentDirectory->name);
        }
        
        fgets(entry,sizeof(entry),stdin);
        char *command=strtok(entry," \n");
        char *argument=strtok(NULL," \n");
        char *argument2=strtok(NULL,"\n");

        if(command==NULL){
            continue;
        }
        if(strcmp(command,"exit")==0){
            saveFileSystem(&root);
            break;
        }

        if(strcmp(command,"mkdir")==0){
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                createDirectory(currentDirectory,argument);
            }
            continue;
        }else if (strcmp(command,"touch")==0)
        {
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                createFile(currentDirectory,argument);
            }
            continue;
        }else if (strcmp(command,"cd")==0)
        {
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                currentDirectory=changeDirectory(currentDirectory,argument);
            }
            continue;
        }else if(strcmp(command,"ls")==0){
            printDirectory(currentDirectory);
        }else if(strcmp(command,"tree")==0){
            printTree(&root,0);
        }else if(strcmp(command,"write")==0){
            if(argument==NULL||argument2==NULL){
                printf("Usage wrong");
            }else{
            writeFile(currentDirectory,argument,argument2);
            }
            continue;
        }else if(strcmp(command,"rm")==0){
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                if(strcmp(argument,"-r")==0){
                    if(argument2==NULL){
                        printf("Usage wrong");
                    }else{
                        deleteDirectoryRecursive(currentDirectory,argument2);
                    }
                    continue;
                }else{
                    deleteFile(currentDirectory,argument);
                }
            }
            continue;
        }
        else if (strcmp(command,"rmdir")==0)
        {
            if(argument==NULL){
                printf("Wrong usage");
            }else{
                deleteDirectory(currentDirectory,argument);
            }
        }else if(strcmp(command,"cat")==0){
            if(argument==NULL){
                printf("Invalid usage of cat");
            }else{
                readFile(currentDirectory,argument);
            }
            continue;
        }else if(strcmp(command,"help")==0){
            printf("ls :list all files and directories from current directory\ntree :Print tree of directory structure\nwrite :write to file\ncat :read file\nrm :remove file\n rm -r :remove directory cascading(recursively)\n rmdir :remove directory\n");
        }else if(strcmp(command,"pwd")==0){
            printWorkingDirectory(currentDirectory);
            printf("\n");
        }else{
            printf("\nUnkown command");
        }
        

    }
    

    return 0;
}