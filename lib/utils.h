#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

long get_file_size(const char *filename);
mode_t get_file_permissions(const char *filename);
int create_directory_if_needed(const char *directory_name);
int copy_bytes(FILE *source, FILE *destination, long byte_count);
void print_usage(void);

#endif