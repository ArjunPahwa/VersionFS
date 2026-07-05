#define FUSE_USE_VERSION 31

#include "filesystem.h"
#include <fuse3/fuse.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

static int versionfs_getattr(const char *path,
                             struct stat *stbuf,
                             struct fuse_file_info *fi)
{
    (void)fi;

    memset(stbuf, 0, sizeof(struct stat));

    if (strcmp(path, "/") == 0)
    {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    Directory *dir = findDirectoryByPath(&root, path);

    if (dir != NULL)
    {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    char parentPath[256];
    char filename[100];

    splitPath(path, parentPath, filename);

    Directory *parent = findDirectoryByPath(&root, parentPath);

    if (parent == NULL)
    {
        return -ENOENT;
    }

    DirectoryEntry *entry = findEntry(parent, filename);

    if (entry == NULL)
    {
        return -ENOENT;
    }

    File *file = findFileByInode(parent, entry->inodeNumber);

    if (file == NULL)
    {
        return -ENOENT;
    }

    stbuf->st_mode = S_IFREG | 0644;
    stbuf->st_nlink = 1;
    stbuf->st_size = inodeTable[file->inodeNumber].size;

    return 0;
}

static int versionfs_readdir(const char *path,
                             void *buf,
                             fuse_fill_dir_t filler,
                             off_t offset,
                             struct fuse_file_info *fi,
                             enum fuse_readdir_flags flags)
{
    (void) offset;
    (void) fi;
    (void) flags;

    Directory *dir = findDirectoryByPath(&root, path);

    if (dir == NULL)
    {
        return -ENOENT;
    }

    filler(buf, ".", NULL, 0, 0);
    filler(buf, "..", NULL, 0, 0);

    for (int i = 0; i < dir->entryCount; i++)
    {
        filler(buf, dir->entries[i].name, NULL, 0, 0);
    }

    return 0;
}

static const struct fuse_operations versionfs_oper = {
    .getattr = versionfs_getattr,
    .readdir = versionfs_readdir,
};

int main(int argc, char *argv[])
{
    printf("Initializing filesystem...\n");

    initializeFileSystem();

    printf("Calling fuse_main...\n");

    int ret = fuse_main(argc, argv, &versionfs_oper, NULL);

    printf("fuse_main returned %d\n", ret);

    return ret;
}