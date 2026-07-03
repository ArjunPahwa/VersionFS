#define FUSE_USE_VERSION 31

#include <fuse3/fuse.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

static int versionfs_getattr(const char *path,
                             struct stat *stbuf,
                             struct fuse_file_info *fi)
{
    (void) fi;

    memset(stbuf, 0, sizeof(struct stat));

    if (strcmp(path, "/") == 0)
    {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    return -ENOENT;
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

    if (strcmp(path, "/") != 0)
        return -ENOENT;

    filler(buf, ".", NULL, 0, 0);
    filler(buf, "..", NULL, 0, 0);

    return 0;
}

static const struct fuse_operations versionfs_oper = {
    .getattr = versionfs_getattr,
    .readdir = versionfs_readdir,
};

int main(int argc, char *argv[])
{
    return fuse_main(argc, argv, &versionfs_oper, NULL);
}