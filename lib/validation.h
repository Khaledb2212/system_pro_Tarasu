#ifndef VALIDATION_H
#define VALIDATION_H

int is_regular_file(const char *filename);
int is_ascii_text_file(const char *filename);
int has_sau_extension(const char *filename);
int validate_file_count(int count);
int validate_total_size(long total_size);

#endif