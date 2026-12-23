#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

#define CSV_LINE_BUF_SIZE 2048
#define CSV_MAX_FIELDS    16

static const char *CSV_HEADER =
    "name,phone1,phone2,phone3,phone4,phone5,email1,email2,email3,email4,email5";

static void strip_line_ending(char *line) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

/* Splits a CSV row on commas in place, preserving empty fields. */
static size_t split_csv_fields(char *line, char *fields[], size_t max_fields) {
    size_t count = 0;
    char *cursor = line;

    while (count < max_fields) {
        fields[count++] = cursor;
        char *comma = strchr(cursor, ',');
        if (comma == NULL) {
            break;
        }
        *comma = '\0';
        cursor = comma + 1;
    }

    return count;
}

static bool is_header_row(const char *line) {
    return str_contains_nocase(line, "name,phone");
}

static void write_sanitized_field(FILE *fp, const char *value) {
    if (value == NULL) {
        return;
    }
    for (const char *p = value; *p != '\0'; p++) {
        if (*p == ',' || *p == '\r' || *p == '\n') {
            fputc(' ', fp);
        } else {
            fputc(*p, fp);
        }
    }
}

AbStatus storage_load(AddressBook *book, bool *created_fresh) {
    if (book == NULL) {
        return AB_ERR_INVALID_ARG;
    }
    if (created_fresh != NULL) {
        *created_fresh = false;
    }

    FILE *fp = fopen(book->file_path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) {
            if (created_fresh != NULL) {
                *created_fresh = true;
            }
            return AB_OK;
        }
        return AB_ERR_IO;
    }

    char line[CSV_LINE_BUF_SIZE];
    bool checked_first_line = false;

    while (fgets(line, sizeof(line), fp) != NULL) {
        strip_line_ending(line);

        /* Skip empty or whitespace-only lines. */
        char probe[CSV_LINE_BUF_SIZE];
        str_copy_safe(probe, sizeof(probe), line);
        str_trim(probe);
        if (probe[0] == '\0') {
            continue;
        }

        if (!checked_first_line) {
            checked_first_line = true;
            int declared_count = 0;
            if (is_header_row(probe) || parse_int_strict(probe, &declared_count)) {
                continue;
            }
        }

        char *fields[CSV_MAX_FIELDS];
        size_t field_count = split_csv_fields(line, fields, CSV_MAX_FIELDS);
        if (field_count < 3) {
            continue;
        }

        for (size_t i = 0; i < field_count; i++) {
            str_trim(fields[i]);
        }

        if (fields[0][0] == '\0') {
            continue;
        }

        Contact contact;
        contact_init(&contact);
        contact_set_name(&contact, fields[0]);

        if (field_count == 3) {
            /* Legacy 3-column CSV: name,phone,email */
            if (fields[1][0] != '\0') {
                contact_set_phone(&contact, contact.phone_count, fields[1]);
            }
            if (fields[2][0] != '\0') {
                str_to_lower(fields[2]);
                contact_set_email(&contact, contact.email_count, fields[2]);
            }
        } else {
            /* Standard 11-column CSV: name, phone1..5, email1..5 */
            size_t phone_end = (field_count < 1 + MAX_PHONES) ? field_count : (1 + MAX_PHONES);
            for (size_t i = 1; i < phone_end; i++) {
                if (fields[i][0] != '\0') {
                    contact_set_phone(&contact, contact.phone_count, fields[i]);
                }
            }

            size_t email_start = 1 + MAX_PHONES;
            size_t email_end = email_start + MAX_EMAILS;
            if (email_end > field_count) {
                email_end = field_count;
            }
            for (size_t i = email_start; i < email_end; i++) {
                if (fields[i][0] != '\0') {
                    str_to_lower(fields[i]);
                    contact_set_email(&contact, contact.email_count, fields[i]);
                }
            }
        }

        AbStatus status = ab_reserve(book, book->count + 1);
        if (status != AB_OK) {
            fclose(fp);
            return status;
        }

        contact.serial_no = book->next_serial_no++;
        book->contacts[book->count++] = contact;
    }

    bool read_error = ferror(fp) != 0;
    fclose(fp);

    if (read_error) {
        return AB_ERR_IO;
    }

    book->dirty = false;
    return AB_OK;
}

AbStatus storage_save(AddressBook *book) {
    if (book == NULL || book->file_path[0] == '\0') {
        return AB_ERR_INVALID_ARG;
    }

    char tmp_path[MAX_PATH_LEN + 8];
    int written = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", book->file_path);
    if (written < 0 || (size_t)written >= sizeof(tmp_path)) {
        return AB_ERR_INVALID_ARG;
    }

    FILE *fp = fopen(tmp_path, "w");
    if (fp == NULL) {
        return AB_ERR_IO;
    }

    fprintf(fp, "%s\n", CSV_HEADER);

    for (size_t i = 0; i < book->count; i++) {
        const Contact *c = &book->contacts[i];
        write_sanitized_field(fp, c->name);

        for (int p = 0; p < MAX_PHONES; p++) {
            fputc(',', fp);
            if (p < c->phone_count) {
                write_sanitized_field(fp, c->phones[p]);
            }
        }

        for (int e = 0; e < MAX_EMAILS; e++) {
            fputc(',', fp);
            if (e < c->email_count) {
                write_sanitized_field(fp, c->emails[e]);
            }
        }

        fputc('\n', fp);
    }

    bool write_error = ferror(fp) != 0;
    if (fclose(fp) != 0 || write_error) {
        remove(tmp_path);
        return AB_ERR_IO;
    }

    if (rename(tmp_path, book->file_path) != 0) {
        /* On Windows, rename() fails when the destination file already exists. */
        remove(book->file_path);
        if (rename(tmp_path, book->file_path) != 0) {
            remove(tmp_path);
            return AB_ERR_IO;
        }
    }

    book->dirty = false;
    return AB_OK;
}
