#include <stdio.h>
#include <stdlib.h>
#include <string.h>



typedef struct{

    char name[50];
    int size;

}Metadata;

typedef struct{

    Metadata meta;

    char content[1024];
    int inodeNumber;
    
}File;

#define MAX_INODES 1000

typedef enum{
    INODE_FILE,
    INODE_DIRECTORY
}inodeType;

typedef struct{

    int inodeNumber;
    inodeType type;
    int size;
    int inUse;

}Inode;

Inode inodeTable[MAX_INODES];
int nextFreeInode=0;

typedef struct{

    char name[50];
    int inodeNumber;

}DirectoryEntry;

typedef struct Directory
{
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




int findFileIndex(Directory *dir,char name[]){

    for(int i=0;i<dir->fileCount;i++){

        if(strcmp(dir->files[i]->meta.name,name)==0){
            return i;
        }

    }

    return -1;
}

File *findFile(Directory *dir,char name[]){

    
    for(int i=0; i<dir->fileCount;i++){

        if(strcmp(name,dir->files[i]->meta.name) == 0){
            return dir->files[i];
        }
    }

    return NULL;
}

Directory *findDirectory(Directory *parent,char name[]){

    
    for(int i=0; i<parent->directoryCount ; i++){
        if(strcmp(parent->subdirectories[i]->name,name)==0)
        {
            return parent->subdirectories[i];
        }

    }

    return NULL;

}

void oldcreateFile(Directory *dir, char name[]){

    if(findFile(dir,name)){
        printf("File already exists with that name");
        return;
    }
    if(dir->fileCount>=100){
        printf("Maximum file count reached");
        return;
    }
    File *newFile=malloc(sizeof(File));
    if(newFile==NULL){
        printf("Memory allocation failed");
        return;
    }
    
    strcpy((*newFile).meta.name,name);
    (*newFile).meta.size=0;
    newFile->content[0]='\0';
    dir->files[dir->fileCount]=newFile;
    dir->fileCount++; 

}

int writeFile(Directory *dir,char name[],char content[]){

    size_t content_size=strlen(content);

    File *file=findFile(dir,name);
    if(!file){
        printf("File not found!");
        return 0;
    }
    if(content_size>=sizeof(file->content)){
        printf("Length of content out of range");
        return 0;
    }

    strcpy(file->content,content);
    file->meta.size=content_size;
    return 1;
}

void readFile(Directory *dir,char name[]){
    File *file=findFile(dir,name);
    if(file==NULL){
        printf("File not found\n");
        return;
    }else{
        printf("%s\n",file->content);
    }

}

int deleteFile(Directory *dir,char name[]){

    int index=findFileIndex(dir,name);
    if(index==-1){
        printf("file not found");
        return 0;
    }

    free(dir->files[index]);
    for(int i=index+1;i<dir->fileCount;i++){

        dir->files[i-1]=dir->files[i];
    }
    dir->fileCount--;
    dir->files[dir->fileCount]=NULL;

    return 1;

}

int oldcreateDirectory(Directory *parent,char name[]){

    if(parent->directoryCount>=100){
        printf("maximum capacity reached");
        return -1;
    }

    for(int i=0 ; i<parent->directoryCount ; i++){
        if(strcmp(parent->subdirectories[i]->name,name)==0){
            printf("Directory alread exists with that name!");
            return -1;
        }
    }
    Directory *newDir=malloc(sizeof(Directory));
    if(newDir==NULL){
        printf("Failed to allocate memory");
        return -1;
    }
    strcpy(newDir->name,name);
    newDir->directoryCount=0;
    newDir->fileCount=0;
    newDir->parent=parent;
    parent->subdirectories[parent->directoryCount]=newDir;
    parent->directoryCount++;
    
    return 1;

 
}

int deleteDirectory(Directory *current,char name[]){

    for(int i=0;i<current->directoryCount;i++){
        if(strcmp(current->subdirectories[i]->name,name)==0){
            if(current->subdirectories[i]->directoryCount==0 && current->subdirectories[i]->fileCount==0){
                free(current->subdirectories[i]);
                for(int j=i+1;j<current->directoryCount;j++){
                    current->subdirectories[j-1]=current->subdirectories[j];
                }
                
                current->directoryCount--;
                current->subdirectories[current->directoryCount]=NULL;
                return 1;
            }
        }
    }

    
    return -1;
}

int deleteDirectoryRecursive(Directory *current, char name[])
{
    for (int i = 0; i < current->directoryCount; i++)
    {
        Directory *dir = current->subdirectories[i];
        if (strcmp(dir->name, name) == 0)
        {
            while (dir->directoryCount > 0)
            {
                deleteDirectoryRecursive(dir,
                                         dir->subdirectories[0]->name);
            }

            while (dir->fileCount > 0)
            {
                deleteFile(dir, dir->files[0]->meta.name);
            }

            free(dir);

            for (int j = i + 1; j < current->directoryCount; j++)
            {
                current->subdirectories[j - 1] =
                    current->subdirectories[j];
            }

            current->directoryCount--;
            current->subdirectories[current->directoryCount] = NULL;

            return 1;
        }
    }

    return -1;
}

void saveDirectory(Directory *dir,FILE *file){

    fprintf(file,"DIR %s\n",dir->name);
    fprintf(file,"%d %d\n",dir->fileCount,dir->directoryCount);

    for(int i=0 ; i<dir->fileCount ; i++){
        fprintf(file, "FILE\n");
        fprintf(file, "%s\n", dir->files[i]->meta.name);
        fprintf(file, "%d\n", dir->files[i]->meta.size);
        fprintf(file, "%s\n", dir->files[i]->content);
    }

    for(int i=0; i<dir->directoryCount;i++){
        saveDirectory(dir->subdirectories[i],file);
    }

}

void saveFileSystem(Directory *root){

    FILE *file=fopen("filesystem.img","w");
    if(file==NULL){
        printf("file failed to open :(");
        return;
    }
    saveDirectory(root,file);
    fclose(file);

    
}

void loadDirectory(Directory *dir,FILE *file){
    char label[10];
    
    fscanf(file,"%s %49s",label,dir->name);
    fscanf(file, "%d %d", &dir->fileCount, &dir->directoryCount);


    for(int i=0 ;i<dir->fileCount;i++){
        File *newFile=malloc(sizeof(File));
        if(newFile==NULL){
            return;
        }

        fscanf(file, "%s", label);                  
        fscanf(file, "%49s", newFile->meta.name);
        fscanf(file, "%d", &newFile->meta.size);

        fgetc(file);

        fgets(newFile->content, sizeof(newFile->content), file);

        newFile->content[strcspn(newFile->content, "\n")] = '\0';

        dir->files[i] = newFile;
    }
    
    for (int i = 0; i < dir->directoryCount; i++)
    {
        Directory *newDir = calloc(1, sizeof(Directory));
        if(newDir==NULL){
            return;
        }

        newDir->parent = dir;

        dir->subdirectories[i] = newDir;

        loadDirectory(newDir,file);
    }

}

void loadFileSystem(Directory *root){
    FILE *file=fopen("filesystem.img","r");

    if(file==NULL){
        return;
    }

    loadDirectory(root,file);
    
    fclose(file);



}





int allocateInode(inodeType type){
    
    for(int i=0 ; i<MAX_INODES ;i++){
        if(inodeTable[i].inUse==0){
            inodeTable[i].inodeNumber=i;
            inodeTable[i].inUse=1;
            inodeTable[i].size=0;
            inodeTable[i].type=type;
            return i;
        }

    }
    return -1;
}

void freeInode(int inodeNumber){
    inodeTable[inodeNumber].inUse=0;
    inodeTable[inodeNumber].size=0;

}

int deleteEntry(Directory *dir, char name[]){

    for(int i=0 ; i<dir->entryCount ; i++){

        if(strcmp(dir->entries[i].name,name)==0){
            int inodeNumber=dir->entries[i].inodeNumber;
            for(int j=i ; j<dir->entryCount-1;j++){
                dir->entries[j]=dir->entries[j+1];
            }
            dir->entryCount--;


            return  inodeNumber;
        }


    }
    return -1;

}



void printDirectory(Directory *dir){
    
    if(dir->fileCount==0 && dir->directoryCount==0){
        printf("Directory empty :(");
        return;
    }

    for(int i=0; i<dir->directoryCount ; i++){
        printf("%s/\n",dir->subdirectories[i]->name);
    }
    
    for(int i=0; i<dir->fileCount;i++){
        printf("%s\n",dir->files[i]->meta.name);
    }



}



DirectoryEntry *findEntry(Directory *dir,char name[]){
    
    for(int i=0 ; i<dir->entryCount ; i++){
        
        if(strcmp(dir->entries[i].name,name)==0){
            return &dir->entries[i];
        }

    }

    return NULL;
}

File *findFileByInode(Directory *dir,int inodeNumber){

    for(int i=0;i<dir->fileCount;i++){
        if(dir->files[i]->inodeNumber==inodeNumber){
            return dir->files[i];
        }
    }

    return NULL;

}

File *newfindFile(Directory *dir, char name[])
{
    DirectoryEntry *entry = findEntry(dir, name);

    if (entry == NULL)
    {
        return NULL;
    }

    return findFileByInode(dir, entry->inodeNumber);
}


void newcreatefile(Directory *dir,char name[]){


    if(findFile(dir,name)){
            printf("File already exists with that name");
            return;
        }
        if(dir->fileCount>=100){
            printf("Maximum file count reached");
            return;
        }
    File *newFile=malloc(sizeof(File));
    if(newFile==NULL){
        printf("Memory allocation failed");
        return;
    }

    newFile->content[0]='\0';
    strcpy(newFile->meta.name,name);

    int inodeNumber=allocateInode(INODE_FILE);
    if(inodeNumber==-1){
        free(newFile);
        printf("No inodes available\n");
        return;
    }
    newFile->inodeNumber=inodeNumber;

    DirectoryEntry newDirectoryEntry;
    newDirectoryEntry.inodeNumber=inodeNumber;
    strcpy(newDirectoryEntry.name,name);
    dir->entries[dir->entryCount]=newDirectoryEntry;
    dir->entryCount++;
    dir->files[dir->fileCount]=newFile;
    dir->fileCount++;

}



int newwriteFile(Directory *dir,char name[],char content[]){

    File *fileToWrite=newfindFile(dir,name);
    if(fileToWrite==NULL){
        return -1;
    }
    size_t contentSize = strlen(content);
    if(contentSize>=sizeof(fileToWrite->content)){
        return -1;
    }
    
    strcpy(fileToWrite->content,content);
    printf("After: '%s'\n", fileToWrite->content);

    inodeTable[fileToWrite->inodeNumber].size=contentSize;

    return 1;
}



void newreadFile(Directory *dir,char name[]){
    File *file=newfindFile(dir,name);
    if(file==NULL){
        printf("File not found\n");
        return;
    }else{
        printf("%s\n",file->content);
    }

}





int newdeleteFile(Directory *dir,char name[]){

    File *file=newfindFile(dir,name);
    if(file==NULL){
        return -1;
    }

    if(deleteEntry(dir,name)==-1){
        return -1;
    }

    int inodeNumber=file->inodeNumber;

    freeInode(inodeNumber);
    free(file);

    for(int i=0; i<dir->fileCount;i++){
        if(dir->files[i]->inodeNumber==inodeNumber){
            for(int j=i;j<dir->fileCount-1;j++){
                dir->files[j]=dir->files[j+1];
            }

            dir->fileCount--;
            dir->files[dir->fileCount]=NULL;

            return 1;
        }
    }

    return -1;
}


int newcreateDirectory(Directory *parent,char name[]){

    if(parent->directoryCount>=100){
        printf("maximum capacity reached");
        return -1;
    }

    for(int i=0 ; i<parent->directoryCount ; i++){
        if(strcmp(parent->subdirectories[i]->name,name)==0){
            printf("Directory alread exists with that name!");
            return -1;
        }
    }
    Directory *newDir=malloc(sizeof(Directory));
    if(newDir==NULL){
        printf("Failed to allocate memory");
        return -1;
    }

    int inodeNumber=allocateInode(INODE_DIRECTORY);
    if(inodeNumber==-1){
        free(newDir);
        printf("Inode number not available");
        return -1;
    }

    strcpy(newDir->name,name);
    newDir->directoryCount=0;
    newDir->parent=parent;
    newDir->fileCount=0;
    newDir->inodeNumber=inodeNumber;
    newDir->entryCount=0;


    DirectoryEntry directoryEntry;
    directoryEntry.inodeNumber=inodeNumber;
    strcpy(directoryEntry.name,name);

    
    parent->subdirectories[parent->directoryCount]=newDir;
    parent->directoryCount++;
    parent->entries[parent->entryCount]=directoryEntry;
    parent->entryCount++;

    return 1;
    
}



Directory *findDirectoryByInode(Directory *parent, int inode){

    for(int i=0 ; i<parent->directoryCount ; i++){

        if(parent->subdirectories[i]->inodeNumber==inode){
            return parent->subdirectories[i];
        }

    }

    return  NULL;
}

Directory *newfindDirectory(Directory *parent,char name[]){

    DirectoryEntry *entry=findEntry(parent,name);

    if(entry==NULL){
        return NULL;
    }

    return findDirectoryByInode(parent,entry->inodeNumber);

}


Directory *changeDirectory(Directory *current,char name[]){

    if(strcmp(name,".")==0){
        return current;
    }


    if(strcmp(name,"..")==0){
        if(current->parent==NULL){
            return current;
        }else{
            return current->parent;
        }
    }

    Directory *dir=newfindDirectory(current,name);

    if(dir==NULL){
        printf("Directory not found");
        return current;
    }
    
    return dir;
    


}

void printTree(Directory *dir,int depth){

    for(int i=0; i<depth; i++){

        printf("      ");

    }

    printf("%s/\n",dir->name);

    for(int i=0; i<dir->fileCount;i++){
        for(int j=0; j<depth+1 ; j++){
            printf("      ");
        }
        
        printf("%s\n",dir->files[i]->meta.name);
    }

    for(int i=0;i<dir->directoryCount;i++){
        printTree(dir->subdirectories[i],depth+1);
    }

}




int newdeleteDirectory(Directory *current,char name[]){

    Directory *dirToDelete=newfindDirectory(current,name);
    if(dirToDelete==NULL){
        return -1;
    }
    if(dirToDelete->directoryCount>0 || dirToDelete->fileCount>0){
        return -1;
    }

    int inodeNumber=dirToDelete->inodeNumber;

    for(int i=0; i<current->directoryCount;i++){
        if(current->subdirectories[i]->inodeNumber==inodeNumber){
            
            deleteEntry(current,name);
            freeInode(inodeNumber);
            free(dirToDelete);

            for(int j=i;j<current->directoryCount-1;j++){
                current->subdirectories[j]=current->subdirectories[j+1];
            }
            current->directoryCount--;
            
            current->subdirectories[current->directoryCount]=NULL;
            
            return 1;
        }
    }

    return -1;

}
int newdeleteDirectoryRecursive(Directory *current, char name[])
{
    Directory *dir = newfindDirectory(current, name);

    if (dir == NULL){
        return -1;
    }

    while (dir->directoryCount > 0){
        newdeleteDirectoryRecursive(dir,dir->subdirectories[0]->name);
    }

    while (dir->fileCount > 0){
        newdeleteFile(dir,dir->files[0]->meta.name);
    }

    return newdeleteDirectory(current, name);
}

void printWorkingDirectory(Directory *current){
    if(current->parent==NULL){
        printf("/");
        return;
    }

    printWorkingDirectory(current->parent);
    printf("%s/",current->name);

}




void newsaveDirectory(Directory *dir,FILE *file){
    fprintf(file, "DIR %s\n", dir->name);
    fprintf(file, "%d %d %d\n",
            dir->fileCount,
            dir->directoryCount,
            dir->entryCount);

    for (int i = 0; i < dir->entryCount; i++)
    {
        fprintf(file, "ENTRY %s %d\n",
                dir->entries[i].name,
                dir->entries[i].inodeNumber);
    }

    for (int i = 0; i < dir->fileCount; i++)
    {
        fprintf(file, "FILE\n");
        fprintf(file, "%d\n", dir->files[i]->inodeNumber);
        fprintf(file, "%s\n", dir->files[i]->meta.name);
        fprintf(file, "%d\n", inodeTable[dir->files[i]->inodeNumber].size);
        fprintf(file, "%s\n", dir->files[i]->content);
    }

    for (int i = 0; i < dir->directoryCount; i++)
    {
        newsaveDirectory(dir->subdirectories[i], file);
    }   
}
void newsaveFileSystem(Directory *root){

    FILE *file=fopen("filesystem.img","w");
    if(file==NULL){
        return;
    }

    fprintf(file,"%d\n",MAX_INODES);
    for(int i=0;i<MAX_INODES;i++){
        fprintf(file,"%d %d %d %d\n",
        inodeTable[i].inodeNumber,
        inodeTable[i].type,
        inodeTable[i].size,
        inodeTable[i].inUse
        );
    }
    newsaveDirectory(root,file);
    fclose(file);

}



void newloadDirectory(Directory *dir,FILE *file){
    char label[20];

    fscanf(file, "%s %49s", label, dir->name);

    fscanf(file, "%d %d %d",
           &dir->fileCount,
           &dir->directoryCount,
           &dir->entryCount);

    for (int i = 0; i < dir->entryCount; i++)
    {
        fscanf(file, "%s %49s %d",
               label,
               dir->entries[i].name,
               &dir->entries[i].inodeNumber);
    }

    for (int i = 0; i < dir->fileCount; i++)
    {
        File *newFile = calloc(1, sizeof(File));

        if (newFile == NULL)
        {
            return;
        }
        int size;
        fscanf(file, "%s", label);                 
        fscanf(file, "%d", &newFile->inodeNumber);
        fscanf(file, "%49s", newFile->meta.name);
        fscanf(file, "%d", &size);

        fgetc(file);                              
        fgets(newFile->content,
              sizeof(newFile->content),
              file);

        newFile->content[strcspn(newFile->content, "\n")] = '\0';

        dir->files[i] = newFile;
    }

    for (int i = 0; i < dir->directoryCount; i++)
    {
        Directory *newDir = calloc(1, sizeof(Directory));

        if (newDir == NULL)
        {
            return;
        }

        newDir->parent = dir;

        dir->subdirectories[i] = newDir;

        newloadDirectory(newDir, file);
    }
}
void newloadFileSystem(Directory *root){
     FILE *file = fopen("filesystem.img", "r");

    if (file == NULL)
    {
        return;
    }

    int totalInodes;

    fscanf(file, "%d", &totalInodes);

    for (int i = 0; i < totalInodes; i++)
    {
        fscanf(file,
               "%d %d %d %d",
               &inodeTable[i].inodeNumber,
               (int *)&inodeTable[i].type,
               &inodeTable[i].size,
               &inodeTable[i].inUse);
    }

    newloadDirectory(root, file);

    fclose(file);
}



int main(){


    Directory root={0};
    strcpy(root.name,"/");
    root.parent=NULL;
    root.fileCount=0;
    root.directoryCount=0;
    root.entryCount=0;

    Directory *currentDirectory=&root;
    char entry[100];
    newloadFileSystem(&root);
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
            newsaveFileSystem(&root);
            break;
        }

        if(strcmp(command,"mkdir")==0){
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                newcreateDirectory(currentDirectory,argument);
            }
            continue;
        }else if (strcmp(command,"touch")==0)
        {
            if(argument==NULL){
                printf("Usage wrong");
            }else{
                newcreatefile(currentDirectory,argument);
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
            newwriteFile(currentDirectory,argument,argument2);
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
                        newdeleteDirectoryRecursive(currentDirectory,argument2);
                    }
                    continue;
                }else{
                    newdeleteFile(currentDirectory,argument);
                }
            }
            continue;
        }
        else if (strcmp(command,"rmdir")==0)
        {
            if(argument==NULL){
                printf("Wrong usage");
            }else{
                newdeleteDirectory(currentDirectory,argument);
            }
        }else if(strcmp(command,"cat")==0){
            if(argument==NULL){
                printf("Invalid usage of cat");
            }else{
                newreadFile(currentDirectory,argument);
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


