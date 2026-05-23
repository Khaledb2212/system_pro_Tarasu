#include "extract.h"
#include "archive.h"
#include "validation.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>

#define MAX_OUTPUT_PATH_LENGTH 1024

static int is_numeric_string(const char *text, int length)
{
    int i;

    for (i = 0; i < length; i++) {
        if (!isdigit((unsigned char)text[i])) {
            return 0;
        }
    }

    return 1;
}

static int parse_metadata_section(
    char *metadata,
    long metadata_size,
    ArchiveEntry entries[],
    int *entry_count
)
{
    char *position;
    char *metadata_end;

    *entry_count = 0;

    position = metadata;
    metadata_end = metadata + metadata_size;

    while (position < metadata_end) {
        char *filename_start;
        char *comma1;
        char *comma2;
        char *record_end;
        char permission_text[16];
        char size_text[32];
        long file_size;
        long permissions;

        if (*position != '|') {
            return 0;
        }

        filename_start = position + 1;
        comma1 = strchr(filename_start, ',');

        if (comma1 == NULL || comma1 >= metadata_end) {
            return 0;
        }

        comma2 = strchr(comma1 + 1, ',');

        if (comma2 == NULL || comma2 >= metadata_end) {
            return 0;
        }

        record_end = strchr(comma2 + 1, '|');

        if (record_end == NULL || record_end > metadata_end) {
            return 0;
        }

        if (*entry_count >= MAX_FILES) {
            return 0;
        }

        if (comma1 == filename_start) {
            return 0;
        }

        if ((comma1 - filename_start) >= MAX_FILENAME_LENGTH) {
            return 0;
        }

        memset(entries[*entry_count].filename, 0, MAX_FILENAME_LENGTH);
        strncpy(
            entries[*entry_count].filename,
            filename_start,
            comma1 - filename_start
        );

        if ((comma2 - comma1 - 1) >= (int)sizeof(permission_text)) {
            return 0;
        }

        memset(permission_text, 0, sizeof(permission_text));
        strncpy(permission_text, comma1 + 1, comma2 - comma1 - 1);

        if ((record_end - comma2 - 1) >= (int)sizeof(size_text)) {
            return 0;
        }

        memset(size_text, 0, sizeof(size_text));
        strncpy(size_text, comma2 + 1, record_end - comma2 - 1);

        permissions = strtol(permission_text, NULL, 8);
        file_size = strtol(size_text, NULL, 10);

        if (permissions < 0 || permissions > 0777) {
            return 0;
        }

        if (file_size < 0) {
            return 0;
        }

        entries[*entry_count].permissions = (mode_t)permissions;
        entries[*entry_count].size = file_size;

        (*entry_count)++;

        position = record_end + 1;
    }

    if (*entry_count <= 0) {
        return 0;
    }

    return 1;
}

static int build_output_path(
    char output_path[],
    const char *directory_name,
    const char *filename
)
{
    if (directory_name == NULL || strlen(directory_name) == 0) {
        if (snprintf(output_path, MAX_OUTPUT_PATH_LENGTH, "%s", filename) >= MAX_OUTPUT_PATH_LENGTH) {
            return 0;
        }
    } else {
        size_t directory_length = strlen(directory_name);

        if (directory_name[directory_length - 1] == '/') {
            if (snprintf(output_path, MAX_OUTPUT_PATH_LENGTH, "%s%s", directory_name, filename) >= MAX_OUTPUT_PATH_LENGTH) {
                return 0;
            }
        } else {
            if (snprintf(output_path, MAX_OUTPUT_PATH_LENGTH, "%s/%s", directory_name, filename) >= MAX_OUTPUT_PATH_LENGTH) {
                return 0;
            }
        }
    }

    return 1;
}

static int read_metadata(FILE *archive_file, char **metadata, long *metadata_size)
{
    char header[HEADER_SIZE_LENGTH + 1];

    if (fread(header, 1, HEADER_SIZE_LENGTH, archive_file) != HEADER_SIZE_LENGTH) {
        return 0;
    }

    header[HEADER_SIZE_LENGTH] = '\0';

    if (!is_numeric_string(header, HEADER_SIZE_LENGTH)) {
        return 0;
    }

    *metadata_size = strtol(header, NULL, 10);

    if (*metadata_size <= 0 || *metadata_size > MAX_METADATA_LENGTH) {
        return 0;
    }

    *metadata = (char *)malloc((size_t)(*metadata_size + 1));

    if (*metadata == NULL) {
        return 0;
    }

    if (fread(*metadata, 1, (size_t)*metadata_size, archive_file) != (size_t)*metadata_size) {
        free(*metadata);
        *metadata = NULL;
        return 0;
    }

    (*metadata)[*metadata_size] = '\0';

    return 1;
}

static int extract_files(
    FILE *archive_file,
    ArchiveEntry entries[],
    int entry_count,
    const char *directory_name
)
{
    int i;

    for (i = 0; i < entry_count; i++) {
        char output_path[MAX_OUTPUT_PATH_LENGTH];
        FILE *output_file;

        if (!build_output_path(output_path, directory_name, entries[i].filename)) {
            return 0;
        }

        output_file = fopen(output_path, "wb");

        if (output_file == NULL) {
            return 0;
        }

        if (copy_bytes(archive_file, output_file, entries[i].size) != 0) {
            fclose(output_file);
            return 0;
        }

        fclose(output_file);

        if (chmod(output_path, entries[i].permissions) != 0) {
            return 0;
        }
    }

    return 1;
}

int extract_archive(int argc, char *argv[])
{
    const char *archive_name;
    const char *directory_name;
    FILE *archive_file;
    char *metadata;
    long metadata_size;
    ArchiveEntry entries[MAX_FILES];
    int entry_count;

    metadata = NULL;
    metadata_size = 0;
    entry_count = 0;

    if (argc < 3 || argc > 4) {
        print_usage();
        return 1;
    }

    archive_name = argv[2];

    if (argc == 4) {
        directory_name = argv[3];
    } else {
        directory_name = NULL;
    }

    if (!has_sau_extension(archive_name) || !is_regular_file(archive_name)) {
        printf("Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    if (directory_name != NULL) {
        if (create_directory_if_needed(directory_name) != 0) {
            printf("Dizin oluşturulamadı!\n");
            return 1;
        }
    }

    archive_file = fopen(archive_name, "rb");

    if (archive_file == NULL) {
        printf("Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    if (!read_metadata(archive_file, &metadata, &metadata_size)) {
        fclose(archive_file);
        printf("Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    if (!parse_metadata_section(metadata, metadata_size, entries, &entry_count)) {
        free(metadata);
        fclose(archive_file);
        printf("Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    if (!extract_files(archive_file, entries, entry_count, directory_name)) {
        free(metadata);
        fclose(archive_file);
        printf("Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    free(metadata);
    fclose(archive_file);

    printf("Files were extracted.\n");

    return 0;
}