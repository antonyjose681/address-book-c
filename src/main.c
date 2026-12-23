#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "address_book.h"
#include "storage.h"
#include "ui.h"

static void print_usage(const char *program) {
    printf("Usage: %s [OPTIONS]\n\n", program);
    printf("Console-based Address Book application written in C11.\n\n");
    printf("Options:\n");
    printf("  -f, --file <path>   Path to CSV database file (default: %s)\n", AB_DEFAULT_DB_PATH);
    printf("  -h, --help          Show this help message and exit\n");
    printf("  -v, --version       Show version information and exit\n");
}

int main(int argc, char *argv[]) {
    const char *db_path = AB_DEFAULT_DB_PATH;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("address-book %s\n", AB_VERSION);
            return EXIT_SUCCESS;
        }
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--file") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: %s requires a file path argument.\n", argv[i]);
                return EXIT_FAILURE;
            }
            db_path = argv[++i];
            continue;
        }

        fprintf(stderr, "Error: Unknown argument '%s'.\n", argv[i]);
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    AddressBook book;
    if (ab_init(&book, db_path) != AB_OK) {
        fprintf(stderr, "Error: Failed to initialize Address Book.\n");
        return EXIT_FAILURE;
    }

    bool created_fresh = false;
    if (storage_load(&book, &created_fresh) != AB_OK) {
        fprintf(stderr, "Error: Failed to load database from '%s'.\n", book.file_path);
        ab_destroy(&book);
        return EXIT_FAILURE;
    }

    if (created_fresh) {
        printf("No existing database at '%s'. Starting with an empty address book.\n",
               book.file_path);
    } else {
        printf("Loaded %zu %s from '%s'.\n",
               book.count,
               (book.count == 1) ? "contact" : "contacts",
               book.file_path);
    }

    ui_run(&book);
    ab_destroy(&book);
    return EXIT_SUCCESS;
}
