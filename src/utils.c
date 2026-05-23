#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

long get_file_size(const char *filename)
{
    struct stat file_info;

    if (stat(filename, &file_info) != 0) {
        return -1;
    }

    return (long)file_info.st_size;
}

mode_t get_file_permissions(const char *filename)
{
    struct stat file_info;

    if (stat(filename, &file_info) != 0) {
        return 0;
    }

    return file_info.st_mode & 0777;
}

int create_directory_if_needed(const char *directory_name)
{
    struct stat dir_info;

    if (directory_name == NULL || strlen(directory_name) == 0) {
        return 0;
    }

    if (stat(directory_name, &dir_info) == 0) {
        if (S_ISDIR(dir_info.st_mode)) {
            return 0;
        } else {
            return -1;
        }
    }

    if (mkdir(directory_name, 0755) != 0) {
        if (errno == EEXIST) {
            return 0;
        }

        return -1;
    }

    return 0;
}

int copy_bytes(FILE *source, FILE *destination, long byte_count)
{
    char buffer[4096];
    long remaining = byte_count;

    while (remaining > 0) {
        size_t bytes_to_read;

        if (remaining > (long)sizeof(buffer)) {
            bytes_to_read = sizeof(buffer);
        } else {
            bytes_to_read = (size_t)remaining;
        }

        size_t bytes_read = fread(buffer, 1, bytes_to_read, source);

        if (bytes_read == 0) {
            return -1;
        }

        size_t bytes_written = fwrite(buffer, 1, bytes_read, destination);

        if (bytes_written != bytes_read) {
            return -1;
        }

        remaining -= (long)bytes_read;
    }

    return 0;
}

void print_usage(void)
{
    printf("Usage:\n");
    printf("  tarsau -b file1 file2 ... [-o archive.sau]\n");
    printf("  tarsau -a archive.sau [directory]\n");
}