#include "archive.h"
#include "extract.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        print_usage();
        return 1;
    }

    if (strcmp(argv[1], "-b") == 0) {
        return build_archive(argc, argv);
    }

    if (strcmp(argv[1], "-a") == 0) {
        return extract_archive(argc, argv);
    }

    print_usage();
    return 1;
}