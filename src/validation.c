#include "validation.h"
#include "archive.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

int is_regular_file(const char *filename)
{
    struct stat file_info;

    if (filename == NULL) {
        return 0;
    }

    if (stat(filename, &file_info) != 0) {
        return 0;
    }

    return S_ISREG(file_info.st_mode);
}

int is_ascii_text_file(const char *filename)
{
    FILE *file;
    unsigned char buffer[4096];
    size_t bytes_read;
    size_t i;

    if (filename == NULL) {
        return 0;
    }

    file = fopen(filename, "rb");

    if (file == NULL) {
        return 0;
    }

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        for (i = 0; i < bytes_read; i++) {
            unsigned char ch = buffer[i];

            if (ch == '\n' || ch == '\r' || ch == '\t') {
                continue;
            }

            if (ch < 32 || ch > 126) {
                fclose(file);
                return 0;
            }
        }
    }

    if (ferror(file)) {
        fclose(file);
        return 0;
    }

    fclose(file);
    return 1;
}

int has_sau_extension(const char *filename)
{
    size_t length;

    if (filename == NULL) {
        return 0;
    }

    length = strlen(filename);

    if (length < 5) {
        return 0;
    }

    return strcmp(filename + length - 4, ".sau") == 0;
}

int validate_file_count(int count)
{
    if (count <= 0 || count > MAX_FILES) {
        return 0;
    }

    return 1;
}

int validate_total_size(long total_size)
{
    if (total_size < 0 || total_size > MAX_TOTAL_SIZE) {
        return 0;
    }

    return 1;
}