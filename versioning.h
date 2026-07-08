#ifndef VERSIONING_H
#define VERSIONING_H

#include <time.h>

typedef struct
{
    int id;
    char message[128];
    time_t timestamp;
} Commit;

int commitFileSystem(const char *message);
int showHistory(void);
int checkoutCommit(int id);
int deleteCommit(int id);

#endif