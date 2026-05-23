#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <sys/types.h>
#include <sys/stat.h>

#define MAX_FILES 32
#define MAX_TOTAL_SIZE (200 * 1024 * 1024)
#define DEFAULT_ARCHIVE_NAME "a.sau"
#define HEADER_SIZE_LENGTH 10
#define MAX_FILENAME_LENGTH 256
#define MAX_METADATA_LENGTH 16384

typedef struct {
    char filename[MAX_FILENAME_LENGTH];
    mode_t permissions;
    long size;
} ArchiveEntry;

int build_archive(int argc, char *argv[]);

#endif