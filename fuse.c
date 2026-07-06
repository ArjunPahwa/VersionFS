#define FUSE_USE_VERSION 31

#include "filesystem.h"
#include <fuse3/fuse.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>



static int versionfs_getattr(const char *path,struct stat *stbuf,struct fuse_file_info *fi)
{
    (void)fi;

    memset(stbuf, 0, sizeof(struct stat));

    if (strcmp(path, "/") == 0){
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    Directory *dir = findDirectoryByPath(&root, path);

    if (dir != NULL){
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    char parentPath[256];
    char filename[100];

    splitPath(path, parentPath, filename);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL){
        return -ENOENT;
    }

    DirectoryEntry *entry = findEntry(parent, filename);

    if (entry == NULL){
        return -ENOENT;
    }

    File *file = findFileByInode(parent, entry->inodeNumber);

    if (file == NULL){
        return -ENOENT;
    }

    stbuf->st_mode = S_IFREG | 0644;
    stbuf->st_nlink = 1;
    stbuf->st_size = inodeTable[file->inodeNumber].size;

    return 0;
}


static int versionfs_readdir(const char *path,void *buf,fuse_fill_dir_t filler,off_t offset,struct fuse_file_info *fi,enum fuse_readdir_flags flags)
{
    (void) offset;
    (void) fi;
    (void) flags;

    Directory *dir = findDirectoryByPath(&root, path);

    if (dir == NULL){
        return -ENOENT;
    }

    filler(buf, ".", NULL, 0, 0);
    filler(buf, "..", NULL, 0, 0);

    for (int i = 0; i < dir->entryCount; i++){
        filler(buf, dir->entries[i].name, NULL, 0, 0);
    }

    return 0;
}

static int versionfs_read(const char *path,char *buf,size_t size,off_t offset,struct fuse_file_info *fi)
{
    (void)fi;

    char parentPath[256];
    char filename[100];

    splitPath(path, parentPath, filename);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL){
        return -ENOENT;
    }

    File *file = findFile(parent, filename);

    if (file == NULL){
        return -ENOENT;
    }

    size_t fileSize = strlen(file->content);

    if (offset >= fileSize){
        return 0;
    }

    if (offset + size > fileSize){
        size = fileSize - offset;
    }

    memcpy(buf, file->content + offset, size);

    return size;
}

static int versionfs_write(const char *path,
                           const char *buf,
                           size_t size,
                           off_t offset,
                           struct fuse_file_info *fi)
{
    (void)fi;
    (void)offset;  

    char parentPath[256];
    char filename[100];

    splitPath(path, parentPath, filename);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
        return -ENOENT;

    char content[1024];

    if (size >= sizeof(content))
        return -EFBIG;

    memcpy(content, buf, size);
    content[size] = '\0';

    if (writeFile(parent, filename, content) == -1)
        return -ENOENT;

    saveFileSystem(&root);

    return size;
}


static int versionfs_mkdir(const char *path, mode_t mode)
{
    (void)mode;

    char parentPath[256];
    char directoryName[100];

    splitPath(path, parentPath, directoryName);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
    {
        return -ENOENT;
    }

    if (createDirectory(parent, directoryName) == -1)
    {
        return -EEXIST;
    }

    printf("Saving filesystem...\n");
    saveFileSystem(&root);
    printf("Filesystem saved.\n");

    return 0;
}

static int versionfs_rmdir(const char *path)
{
    char parentPath[256];
    char directoryName[100];

    splitPath(path, parentPath, directoryName);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
        return -ENOENT;

    if (deleteDirectory(parent, directoryName) == -1)
        return -ENOTEMPTY;  

    saveFileSystem(&root);

    return 0;
}

static int versionfs_create(const char *path,mode_t mode,struct fuse_file_info *fi)
{
    (void)mode;
    (void)fi;

    char parentPath[256];
    char fileName[100];

    splitPath(path, parentPath, fileName);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
    {
        return -ENOENT;
    }

    if (findFile(parent, fileName) != NULL)
    {
        return -EEXIST;
    }

    createFile(parent, fileName);

    saveFileSystem(&root);

    return 0;
}   

static int versionfs_unlink(const char *path)
{
    char parentPath[256];
    char filename[100];

    splitPath(path, parentPath, filename);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
        return -ENOENT;

    if (deleteFile(parent, filename) == -1)
        return -ENOENT;

    saveFileSystem(&root);

    return 0;
}



static int versionfs_utimens(const char *path,
                             const struct timespec tv[2],
                             struct fuse_file_info *fi)
{
    (void)path;
    (void)tv;
    (void)fi;

    return 0;
}




static const struct fuse_operations versionfs_oper = {
    .getattr = versionfs_getattr,
    .readdir = versionfs_readdir,
    .read=versionfs_read,
    .write=versionfs_write,
    .mkdir=versionfs_mkdir,
    .rmdir=versionfs_rmdir,
    .create=versionfs_create,
    .unlink=versionfs_unlink,
    .utimens=versionfs_utimens,
};






int main(int argc, char *argv[]){
    

    printf("Initializing filesystem...\n");

    initializeFileSystem();

    printf("Calling fuse_main...\n");

    int ret = fuse_main(argc, argv, &versionfs_oper, NULL);

    printf("fuse_main returned %d\n", ret);

    return ret;
}