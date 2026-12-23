#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage.h"
#include "utils.h"
#include "validation.h"

typedef enum {
    INPUT_OK = 0,
    INPUT_EMPTY,
    INPUT_EOF
} InputStatus;

static InputStatus read_line(char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return INPUT_EOF;
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return INPUT_EOF;
    }

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else {
        /* Drain any remaining characters from an overlong line. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
    }

    if (len > 0 && buf[len - 1] == '\r') {
        buf[--len] = '\0';
    }

    str_trim(buf);
    return (buf[0] == '\0') ? INPUT_EMPTY : INPUT_OK;
}

static InputStatus prompt_int(const char *prompt, int min_val, int max_val, int *out) {
    char line[64];
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);

        InputStatus st = read_line(line, sizeof(line));
        if (st == INPUT_EOF) {
            return INPUT_EOF;
        }
        if (st == INPUT_EMPTY) {
            printf("Please enter a number between %d and %d.\n", min_val, max_val);
            continue;
        }

        int value = 0;
        if (!parse_int_strict(line, &value) || value < min_val || value > max_val) {
            printf("Invalid option! Please enter a number between %d and %d.\n",
                   min_val, max_val);
            continue;
        }

        *out = value;
        return INPUT_OK;
    }
}

static void print_banner(const char *subtitle) {
    printf("\n####### Address Book #######\n");
    printf("####### %s\n\n", subtitle);
}

static void print_contact_card(const Contact *c, bool show_serial) {
    if (show_serial) {
        printf("   S.No     : %d\n", c->serial_no);
    }
    printf("1. Name     : %s\n", (c->name[0] != '\0') ? c->name : "(not set)");

    if (c->phone_count == 0) {
        printf("2. Phone No : (none)\n");
    } else {
        for (int i = 0; i < c->phone_count; i++) {
            if (i == 0) {
                printf("2. Phone No 1 : %s\n", c->phones[i]);
            } else {
                printf("   Phone No %d : %s\n", i + 1, c->phones[i]);
            }
        }
    }

    if (c->email_count == 0) {
        printf("3. Email ID : (none)\n");
    } else {
        for (int i = 0; i < c->email_count; i++) {
            if (i == 0) {
                printf("3. Email ID 1 : %s\n", c->emails[i]);
            } else {
                printf("   Email ID %d : %s\n", i + 1, c->emails[i]);
            }
        }
    }
}

static void print_table_page(const AddressBook *book,
                             const size_t *indices,
                             size_t total,
                             size_t page,
                             size_t per_page) {
    size_t start = page * per_page;
    size_t end = start + per_page;
    if (end > total) {
        end = total;
    }

    printf("========================================================================================\n");
    printf(": %-5s : %-24s : %-18s : %-28s :\n", "S.No", "Name", "Phone No", "Email ID");
    printf("========================================================================================\n");

    for (size_t i = start; i < end; i++) {
        const Contact *c = &book->contacts[indices[i]];
        int rows = 1;
        if (c->phone_count > rows) {
            rows = c->phone_count;
        }
        if (c->email_count > rows) {
            rows = c->email_count;
        }

        for (int r = 0; r < rows; r++) {
            const char *phone = (r < c->phone_count) ? c->phones[r] : "";
            const char *email = (r < c->email_count) ? c->emails[r] : "";
            if (r == 0) {
                printf(": %-5d : %-24.24s : %-18.18s : %-28.28s :\n",
                       c->serial_no, c->name, phone, email);
            } else {
                printf(": %-5s : %-24s : %-18.18s : %-28.28s :\n",
                       "", "", phone, email);
            }
        }

        if (i + 1 < end) {
            printf("----------------------------------------------------------------------------------------\n");
        }
    }

    printf("========================================================================================\n");
}

/*
 * Interactive paginated viewer.
 * If allow_select is true, allows pressing 's' to select a contact by S.No.
 * Returns the selected contact index into book->contacts, or -1 if cancelled/EOF.
 */
static int browse_results(const AddressBook *book,
                          const size_t *indices,
                          size_t total,
                          const char *title,
                          bool allow_select) {
    size_t total_pages = (total + CONTACTS_PER_PAGE - 1) / CONTACTS_PER_PAGE;
    size_t page = 0;
    char input[64];

    for (;;) {
        print_banner(title);
        print_table_page(book, indices, total, page, CONTACTS_PER_PAGE);
        printf("Showing page %zu of %zu (%zu %s)\n",
               page + 1, total_pages, total, (total == 1) ? "contact" : "contacts");

        printf("Press:");
        if (allow_select) {
            printf(" [s] Select |");
        }
        if (total_pages > 1) {
            printf(" [n] Next | [p] Prev |");
        }
        printf(" [q] Back: ");
        fflush(stdout);

        InputStatus st = read_line(input, sizeof(input));
        if (st == INPUT_EOF) {
            return -1;
        }
        if (st == INPUT_EMPTY) {
            continue;
        }

        char cmd = (char)tolower((unsigned char)input[0]);
        if (cmd == 'q') {
            return -1;
        }
        if (cmd == 'n' && total_pages > 1) {
            if (page + 1 < total_pages) {
                page++;
            } else {
                printf("Already on the last page.\n");
            }
            continue;
        }
        if (cmd == 'p' && total_pages > 1) {
            if (page > 0) {
                page--;
            } else {
                printf("Already on the first page.\n");
            }
            continue;
        }
        if (allow_select && cmd == 's') {
            printf("Select a Serial Number (S.No): ");
            fflush(stdout);

            InputStatus sel_st = read_line(input, sizeof(input));
            if (sel_st == INPUT_EOF) {
                return -1;
            }
            int serial = 0;
            if (sel_st != INPUT_OK || !parse_int_strict(input, &serial)) {
                printf("Invalid Serial Number.\n");
                continue;
            }

            /* Ensure the selected S.No belongs to the current result set. */
            for (size_t i = 0; i < total; i++) {
                if (book->contacts[indices[i]].serial_no == serial) {
                    return (int)indices[i];
                }
            }
            printf("Serial Number %d is not in the listed results.\n", serial);
            continue;
        }

        printf("Unknown command '%s'.\n", input);
    }
}

static bool prompt_search_criteria(const char *title, SearchField *out_field,
                                   char *query_buf, size_t query_size) {
    print_banner(title);
    printf("0. Back\n");
    printf("1. Name\n");
    printf("2. Phone No\n");
    printf("3. Email ID\n");
    printf("4. Serial No\n\n");

    int choice = 0;
    if (prompt_int("Please select an option: ", 0, 4, &choice) == INPUT_EOF || choice == 0) {
        return false;
    }

    const char *label = "search term";
    switch (choice) {
        case 1: label = "Name"; break;
        case 2: label = "Phone No"; break;
        case 3: label = "Email ID"; break;
        case 4: label = "Serial No"; break;
        default: break;
    }

    for (;;) {
        printf("Enter the %s (leave empty to cancel): ", label);
        fflush(stdout);

        InputStatus st = read_line(query_buf, query_size);
        if (st == INPUT_EOF || st == INPUT_EMPTY) {
            return false;
        }
        if (choice == SEARCH_BY_SERIAL) {
            int dummy = 0;
            if (!parse_int_strict(query_buf, &dummy) || dummy <= 0) {
                printf("Serial No must be a positive integer.\n");
                continue;
            }
        }
        *out_field = (SearchField)choice;
        return true;
    }
}

static bool edit_contact_phone_field(const AddressBook *book, Contact *target, int ignore_index) {
    int slot_1based = 1;
    if (target->phone_count > 0) {
        int max_slot = (target->phone_count < MAX_PHONES) ? (target->phone_count + 1) : MAX_PHONES;
        char prompt[128];
        snprintf(prompt, sizeof(prompt),
                 "Enter Phone Number index to add/edit (1-%d, Max %d, 0 to cancel): ",
                 max_slot, MAX_PHONES);

        if (prompt_int(prompt, 0, max_slot, &slot_1based) == INPUT_EOF || slot_1based == 0) {
            return false;
        }
    }

    int slot = slot_1based - 1;
    bool editing_existing = (slot < target->phone_count);

    char raw[128];
    char normalized[MAX_PHONE_LEN];
    for (;;) {
        if (editing_existing) {
            printf("Enter Phone Number %d [Just press Enter to remove '%s']: ",
                   slot_1based, target->phones[slot]);
        } else {
            printf("Enter Phone Number %d [Press Enter to cancel]: ", slot_1based);
        }
        fflush(stdout);

        InputStatus st = read_line(raw, sizeof(raw));
        if (st == INPUT_EOF) {
            return false;
        }
        if (st == INPUT_EMPTY) {
            if (editing_existing) {
                contact_remove_phone(target, slot);
                printf("Phone Number %d removed.\n", slot_1based);
                return true;
            }
            return false;
        }

        ValidationError err = validate_and_normalize_phone(raw, normalized, sizeof(normalized));
        if (err != VAL_OK) {
            printf("Error: %s\n", validation_error_message(err));
            continue;
        }

        if (contact_has_phone(target, normalized, editing_existing ? slot : -1)) {
            printf("Error: This phone number is already listed on this contact.\n");
            continue;
        }
        if (ab_phone_exists(book, normalized, ignore_index)) {
            printf("Error: This phone number already exists in another contact.\n");
            continue;
        }

        contact_set_phone(target, slot, normalized);
        printf("Phone Number %d saved: %s\n", slot_1based, normalized);
        return true;
    }
}

static bool edit_contact_email_field(const AddressBook *book, Contact *target, int ignore_index) {
    int slot_1based = 1;
    if (target->email_count > 0) {
        int max_slot = (target->email_count < MAX_EMAILS) ? (target->email_count + 1) : MAX_EMAILS;
        char prompt[128];
        snprintf(prompt, sizeof(prompt),
                 "Enter Email ID index to add/edit (1-%d, Max %d, 0 to cancel): ",
                 max_slot, MAX_EMAILS);

        if (prompt_int(prompt, 0, max_slot, &slot_1based) == INPUT_EOF || slot_1based == 0) {
            return false;
        }
    }

    int slot = slot_1based - 1;
    bool editing_existing = (slot < target->email_count);

    char raw[128];
    char normalized[MAX_EMAIL_LEN];
    for (;;) {
        if (editing_existing) {
            printf("Enter Email ID %d [Just press Enter to remove '%s']: ",
                   slot_1based, target->emails[slot]);
        } else {
            printf("Enter Email ID %d [Press Enter to cancel]: ", slot_1based);
        }
        fflush(stdout);

        InputStatus st = read_line(raw, sizeof(raw));
        if (st == INPUT_EOF) {
            return false;
        }
        if (st == INPUT_EMPTY) {
            if (editing_existing) {
                contact_remove_email(target, slot);
                printf("Email ID %d removed.\n", slot_1based);
                return true;
            }
            return false;
        }

        ValidationError err = validate_and_normalize_email(raw, normalized, sizeof(normalized));
        if (err != VAL_OK) {
            printf("Error: %s\n", validation_error_message(err));
            continue;
        }

        if (contact_has_email(target, normalized, editing_existing ? slot : -1)) {
            printf("Error: This email address is already listed on this contact.\n");
            continue;
        }
        if (ab_email_exists(book, normalized, ignore_index)) {
            printf("Error: This email address already exists in another contact.\n");
            continue;
        }

        contact_set_email(target, slot, normalized);
        printf("Email ID %d saved: %s\n", slot_1based, normalized);
        return true;
    }
}

static bool edit_contact_name_field(Contact *target) {
    char raw[128];
    char normalized[MAX_NAME_LEN];

    for (;;) {
        printf("Enter Name [Press Enter to cancel]: ");
        fflush(stdout);

        InputStatus st = read_line(raw, sizeof(raw));
        if (st == INPUT_EOF || st == INPUT_EMPTY) {
            return false;
        }

        ValidationError err = validate_and_normalize_name(raw, normalized, sizeof(normalized));
        if (err != VAL_OK) {
            printf("Error: %s\n", validation_error_message(err));
            continue;
        }

        contact_set_name(target, normalized);
        printf("Name saved: %s\n", normalized);
        return true;
    }
}

void ui_add_contact(AddressBook *book) {
    Contact draft;
    contact_init(&draft);

    for (;;) {
        print_banner("Add Contact:");
        printf("0. Save & Back\n");
        print_contact_card(&draft, false);
        printf("4. Discard & Cancel\n\n");

        int choice = 0;
        if (prompt_int("Please select an option: ", 0, 4, &choice) == INPUT_EOF) {
            return;
        }

        switch (choice) {
            case 0: {
                if (draft.name[0] == '\0') {
                    if (draft.phone_count == 0 && draft.email_count == 0) {
                        return;
                    }
                    printf("Name is required to save a contact (select 1 to enter Name, or 4 to cancel).\n");
                    break;
                }
                int serial = 0;
                AbStatus st = ab_add_contact(book, &draft, &serial);
                if (st == AB_OK) {
                    printf("Contact '%s' added successfully (S.No %d).\n", draft.name, serial);
                } else if (st == AB_ERR_DUPLICATE) {
                    printf("Error: Duplicate phone or email detected.\n");
                } else {
                    printf("Error: Unable to add contact (out of memory).\n");
                }
                return;
            }

            case 1:
                edit_contact_name_field(&draft);
                break;

            case 2:
                edit_contact_phone_field(book, &draft, -1);
                break;

            case 3:
                edit_contact_email_field(book, &draft, -1);
                break;

            case 4:
                printf("Add contact cancelled.\n");
                return;

            default:
                break;
        }
    }
}

void ui_search_contacts(const AddressBook *book) {
    if (book->count == 0) {
        printf("\nNo contacts in the address book.\n");
        return;
    }

    size_t *matches = malloc(book->count * sizeof(size_t));
    if (matches == NULL) {
        printf("Error: Out of memory.\n");
        return;
    }

    for (;;) {
        SearchField field;
        char query[MAX_EMAIL_LEN];
        if (!prompt_search_criteria("Search Contact by:", &field, query, sizeof(query))) {
            break;
        }

        size_t match_count = ab_search(book, field, query, matches, book->count);
        if (match_count == 0) {
            printf("\nNo contacts found matching \"%s\".\n", query);
            continue;
        }

        browse_results(book, matches, match_count, "Search Result:", false);
    }

    free(matches);
}

void ui_edit_contact(AddressBook *book) {
    if (book->count == 0) {
        printf("\nNo contacts available to edit.\n");
        return;
    }

    size_t *matches = malloc(book->count * sizeof(size_t));
    if (matches == NULL) {
        printf("Error: Out of memory.\n");
        return;
    }

    SearchField field;
    char query[MAX_EMAIL_LEN];
    if (!prompt_search_criteria("Search Contact to Edit by:", &field, query, sizeof(query))) {
        free(matches);
        return;
    }

    size_t match_count = ab_search(book, field, query, matches, book->count);
    if (match_count == 0) {
        printf("\nNo contacts found matching \"%s\".\n", query);
        free(matches);
        return;
    }

    int selected_idx = browse_results(book, matches, match_count, "Search Result:", true);
    free(matches);

    if (selected_idx < 0) {
        printf("Edit cancelled.\n");
        return;
    }

    Contact *target = &book->contacts[selected_idx];
    for (;;) {
        print_banner("Edit Contact:");
        printf("0. Back\n");
        print_contact_card(target, true);
        printf("\n");

        int choice = 0;
        if (prompt_int("Please select an option: ", 0, 3, &choice) == INPUT_EOF || choice == 0) {
            return;
        }

        bool modified = false;
        switch (choice) {
            case 1:
                modified = edit_contact_name_field(target);
                break;
            case 2:
                modified = edit_contact_phone_field(book, target, selected_idx);
                break;
            case 3:
                modified = edit_contact_email_field(book, target, selected_idx);
                break;
            default:
                break;
        }

        if (modified) {
            book->dirty = true;
        }
    }
}

void ui_delete_contact(AddressBook *book) {
    if (book->count == 0) {
        printf("\nNo contacts available to delete.\n");
        return;
    }

    size_t *matches = malloc(book->count * sizeof(size_t));
    if (matches == NULL) {
        printf("Error: Out of memory.\n");
        return;
    }

    SearchField field;
    char query[MAX_EMAIL_LEN];
    if (!prompt_search_criteria("Search Contact to Delete by:", &field, query, sizeof(query))) {
        free(matches);
        return;
    }

    size_t match_count = ab_search(book, field, query, matches, book->count);
    if (match_count == 0) {
        printf("\nNo contacts found matching \"%s\".\n", query);
        free(matches);
        return;
    }

    int selected_idx = browse_results(book, matches, match_count, "Search Result:", true);
    free(matches);

    if (selected_idx < 0) {
        printf("Deletion cancelled.\n");
        return;
    }

    const Contact *target = &book->contacts[selected_idx];
    print_banner("Delete Contact:");
    print_contact_card(target, true);

    printf("\nEnter 'Y' to delete [Press any other key to cancel]: ");
    fflush(stdout);

    char confirm[32];
    if (read_line(confirm, sizeof(confirm)) == INPUT_OK &&
        (confirm[0] == 'Y' || confirm[0] == 'y') && confirm[1] == '\0') {
        char deleted_name[MAX_NAME_LEN];
        int deleted_serial = target->serial_no;
        str_copy_safe(deleted_name, sizeof(deleted_name), target->name);

        if (ab_delete_by_index(book, (size_t)selected_idx) == AB_OK) {
            printf("Contact '%s' (S.No %d) deleted successfully.\n", deleted_name, deleted_serial);
        }
    } else {
        printf("Deletion cancelled.\n");
    }
}

void ui_list_contacts(const AddressBook *book) {
    if (book->count == 0) {
        printf("\nNo contacts found.\n");
        return;
    }

    size_t *all_indices = malloc(book->count * sizeof(size_t));
    if (all_indices == NULL) {
        printf("Error: Out of memory.\n");
        return;
    }

    for (size_t i = 0; i < book->count; i++) {
        all_indices[i] = i;
    }

    browse_results(book, all_indices, book->count, "Contact List:", false);
    free(all_indices);
}

void ui_save_contacts(AddressBook *book) {
    if (storage_save(book) == AB_OK) {
        printf("\nDone. Saved %zu %s to %s.\n",
               book->count,
               (book->count == 1) ? "contact" : "contacts",
               book->file_path);
    } else {
        printf("\nError: Failed to save contacts to %s.\n", book->file_path);
    }
}

void ui_sort_contacts(AddressBook *book) {
    if (book->count < 2) {
        printf("\nNot enough contacts to sort.\n");
        return;
    }

    print_banner("Sort Contacts by:");
    printf("0. Back\n");
    printf("1. Name (A-Z)\n");
    printf("2. Name (Z-A)\n");
    printf("3. Serial No (Ascending)\n");
    printf("4. Primary Email (A-Z)\n\n");

    int choice = 0;
    if (prompt_int("Please select an option: ", 0, 4, &choice) == INPUT_EOF || choice == 0) {
        return;
    }

    ab_sort(book, (SortField)choice);
    printf("Contacts sorted successfully.\n");
}

static bool confirm_exit_and_save(AddressBook *book) {
    if (!book->dirty) {
        printf("Exiting Address Book. Goodbye!\n");
        return true;
    }

    char ans[32];
    for (;;) {
        printf("You have unsaved changes. Enter 'Y' to Save or 'N' to Ignore: ");
        fflush(stdout);

        InputStatus st = read_line(ans, sizeof(ans));
        if (st == INPUT_EOF) {
            printf("\nEOF reached. Exiting without saving.\n");
            return true;
        }
        if (st == INPUT_OK && ans[1] == '\0') {
            char c = (char)tolower((unsigned char)ans[0]);
            if (c == 'y') {
                if (storage_save(book) == AB_OK) {
                    printf("Exiting. Data saved in %s\n", book->file_path);
                    return true;
                }
                printf("Error: Could not save to %s.\n", book->file_path);
                return false;
            }
            if (c == 'n') {
                printf("Exiting without saving changes.\n");
                return true;
            }
        }
        printf("Please enter 'Y' or 'N'.\n");
    }
}

void ui_run(AddressBook *book) {
    for (;;) {
        print_banner("Features:");
        printf("0. Exit\n");
        printf("1. Add Contact\n");
        printf("2. Search Contact\n");
        printf("3. Edit Contact\n");
        printf("4. Delete Contact\n");
        printf("5. List Contacts\n");
        printf("6. Save%s\n", book->dirty ? " *" : "");
        printf("7. Sort Contacts\n\n");

        int choice = 0;
        if (prompt_int("Please select an option: ", 0, 7, &choice) == INPUT_EOF) {
            printf("\n");
            confirm_exit_and_save(book);
            return;
        }

        switch (choice) {
            case 0:
                if (confirm_exit_and_save(book)) {
                    return;
                }
                break;
            case 1:
                ui_add_contact(book);
                break;
            case 2:
                ui_search_contacts(book);
                break;
            case 3:
                ui_edit_contact(book);
                break;
            case 4:
                ui_delete_contact(book);
                break;
            case 5:
                ui_list_contacts(book);
                break;
            case 6:
                ui_save_contacts(book);
                break;
            case 7:
                ui_sort_contacts(book);
                break;
            default:
                break;
        }
    }
}
