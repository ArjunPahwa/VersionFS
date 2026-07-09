CC = gcc
CFLAGS = -Wall -Wextra
FUSEFLAGS = $(shell pkg-config --cflags --libs fuse3)

all: versionfs versionfsctl shell

versionfs: fuse.c filesystem.c versioning.c
	$(CC) $(CFLAGS) fuse.c filesystem.c versioning.c -o versionfs $(FUSEFLAGS)

versionfsctl: versionfsctl.c filesystem.c versioning.c
	$(CC) $(CFLAGS) versionfsctl.c filesystem.c versioning.c -o versionfsctl

shell: shell.c filesystem.c versioning.c
	$(CC) $(CFLAGS) shell.c filesystem.c versioning.c -o shell

clean:
	rm -f versionfs versionfsctl shell *.o