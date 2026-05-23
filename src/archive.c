#include "archive.h"
#include "validation.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *get_base_filename(const char *path)
{
    const char *slash_position;

    if (path == NULL) {
        return NULL;
    }

    slash_position = strrchr(path, '/');

    if (slash_position == NULL) {
        return path;
    }

    return slash_position + 1;
}

static int parse_build_arguments(
    int argc,
    char *argv[],
    char *input_files[],
    int *input_count,
    const char **archive_name
)
{
    int i;

    *input_count = 0;
    *archive_name = DEFAULT_ARCHIVE_NAME;

    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) {
                return 0;
            }

            *archive_name = argv[i + 1];

            if (i + 2 != argc) {
                return 0;
            }

            break;
        }

        if (*input_count >= MAX_FILES) {
            return 0;
        }

        input_files[*input_count] = argv[i];
        (*input_count)++;
    }

    if (!validate_file_count(*input_count)) {
        return 0;
    }

    return 1;
}

static int collect_archive_entries(
    char *input_files[],
    int input_count,
    ArchiveEntry entries[],
    long *total_size
)
{
    int i;

    *total_size = 0;

    for (i = 0; i < input_count; i++) {
        long file_size;
        mode_t permissions;
        const char *base_filename;

        if (!is_regular_file(input_files[i]) || !is_ascii_text_file(input_files[i])) {
            printf("%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            return 0;
        }

        file_size = get_file_size(input_files[i]);

        if (file_size < 0) {
            printf("%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            return 0;
        }

        *total_size += file_size;

        if (!validate_total_size(*total_size)) {
            printf("Giriş dosyalarının toplam boyutu 200 MB'ı geçemez!\n");
            return 0;
        }

        permissions = get_file_permissions(input_files[i]);
        base_filename = get_base_filename(input_files[i]);

        if (base_filename == NULL || strlen(base_filename) == 0) {
            printf("%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            return 0;
        }

        snprintf(entries[i].filename, MAX_FILENAME_LENGTH, "%s", base_filename);
        entries[i].permissions = permissions;
        entries[i].size = file_size;
    }

    return 1;
}

static int create_metadata_section(
    ArchiveEntry entries[],
    int input_count,
    char metadata[],
    long *metadata_size
)
{
    int i;

    metadata[0] = '\0';

    for (i = 0; i < input_count; i++) {
        char record[512];
        int written;

        written = snprintf(
            record,
            sizeof(record),
            "|%s,%04o,%ld|",
            entries[i].filename,
            (unsigned int)(entries[i].permissions & 0777),
            entries[i].size
        );

        if (written < 0 || written >= (int)sizeof(record)) {
            return 0;
        }

        if (strlen(metadata) + strlen(record) >= MAX_METADATA_LENGTH) {
            return 0;
        }

        strcat(metadata, record);
    }

    *metadata_size = (long)strlen(metadata);

    return 1;
}

static int write_archive_file(
    const char *archive_name,
    char *input_files[],
    int input_count,
    const char metadata[],
    long metadata_size
)
{
    FILE *archive_file;
    char header[HEADER_SIZE_LENGTH + 1];
    int i;

    archive_file = fopen(archive_name, "wb");

    if (archive_file == NULL) {
        printf("Arşiv dosyası oluşturulamadı!\n");
        return 0;
    }

    snprintf(header, sizeof(header), "%010ld", metadata_size);

    if (fwrite(header, 1, HEADER_SIZE_LENGTH, archive_file) != HEADER_SIZE_LENGTH) {
        fclose(archive_file);
        remove(archive_name);
        printf("Arşiv dosyası oluşturulamadı!\n");
        return 0;
    }

    if (fwrite(metadata, 1, metadata_size, archive_file) != (size_t)metadata_size) {
        fclose(archive_file);
        remove(archive_name);
        printf("Arşiv dosyası oluşturulamadı!\n");
        return 0;
    }

    for (i = 0; i < input_count; i++) {
        FILE *input_file;
        long file_size;

        input_file = fopen(input_files[i], "rb");

        if (input_file == NULL) {
            fclose(archive_file);
            remove(archive_name);
            printf("%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            return 0;
        }

        file_size = get_file_size(input_files[i]);

        if (copy_bytes(input_file, archive_file, file_size) != 0) {
            fclose(input_file);
            fclose(archive_file);
            remove(archive_name);
            printf("Arşiv dosyası oluşturulamadı!\n");
            return 0;
        }

        fclose(input_file);
    }

    fclose(archive_file);

    return 1;
}

int build_archive(int argc, char *argv[])
{
    char *input_files[MAX_FILES];
    ArchiveEntry entries[MAX_FILES];
    int input_count;
    const char *archive_name;
    long total_size;
    char metadata[MAX_METADATA_LENGTH];
    long metadata_size;

    if (!parse_build_arguments(argc, argv, input_files, &input_count, &archive_name)) {
        print_usage();
        return 1;
    }

    if (!has_sau_extension(archive_name)) {
        printf("Arşiv dosya adı .sau ile bitmelidir!\n");
        return 1;
    }

    if (!collect_archive_entries(input_files, input_count, entries, &total_size)) {
        return 1;
    }

    if (!create_metadata_section(entries, input_count, metadata, &metadata_size)) {
        printf("Arşiv metadata bölümü oluşturulamadı!\n");
        return 1;
    }

    if (!write_archive_file(archive_name, input_files, input_count, metadata, metadata_size)) {
        return 1;
    }

    printf("Files were combined.\n");

    return 0;
}