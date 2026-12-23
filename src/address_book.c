#include "address_book.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

#define INITIAL_CAPACITY 16

AbStatus ab_init(AddressBook *book, const char *file_path) {
    if (book == NULL) {
        return AB_ERR_INVALID_ARG;
    }

    memset(book, 0, sizeof(*book));
    book->next_serial_no = 1;
    book->dirty = false;

    const char *path = (file_path != NULL && file_path[0] != '\0')
                           ? file_path
                           : AB_DEFAULT_DB_PATH;
    str_copy_safe(book->file_path, sizeof(book->file_path), path);
    return AB_OK;
}

void ab_destroy(AddressBook *book) {
    if (book == NULL) {
        return;
    }
    free(book->contacts);
    memset(book, 0, sizeof(*book));
}

AbStatus ab_reserve(AddressBook *book, size_t min_capacity) {
    if (book == NULL) {
        return AB_ERR_INVALID_ARG;
    }
    if (min_capacity <= book->capacity) {
        return AB_OK;
    }

    size_t new_capacity = (book->capacity == 0) ? INITIAL_CAPACITY : book->capacity;
    while (new_capacity < min_capacity) {
        if (new_capacity > SIZE_MAX / 2) {
            new_capacity = min_capacity;
            break;
        }
        new_capacity *= 2;
    }

    if (new_capacity > SIZE_MAX / sizeof(Contact)) {
        return AB_ERR_NOMEM;
    }

    Contact *resized = realloc(book->contacts, new_capacity * sizeof(Contact));
    if (resized == NULL) {
        return AB_ERR_NOMEM;
    }

    book->contacts = resized;
    book->capacity = new_capacity;
    return AB_OK;
}

void contact_init(Contact *contact) {
    if (contact == NULL) {
        return;
    }
    memset(contact, 0, sizeof(*contact));
}

AbStatus contact_set_name(Contact *contact, const char *name) {
    if (contact == NULL || name == NULL || name[0] == '\0') {
        return AB_ERR_INVALID_ARG;
    }
    str_copy_safe(contact->name, sizeof(contact->name), name);
    return AB_OK;
}

AbStatus contact_set_phone(Contact *contact, int index, const char *phone) {
    if (contact == NULL || phone == NULL || phone[0] == '\0') {
        return AB_ERR_INVALID_ARG;
    }
    if (index < 0 || index >= MAX_PHONES) {
        return AB_ERR_LIMIT_REACHED;
    }

    int slot = (index >= contact->phone_count) ? contact->phone_count : index;
    if (slot >= MAX_PHONES) {
        return AB_ERR_LIMIT_REACHED;
    }

    if (contact_has_phone(contact, phone, (slot < contact->phone_count) ? slot : -1)) {
        return AB_ERR_DUPLICATE;
    }

    str_copy_safe(contact->phones[slot], sizeof(contact->phones[slot]), phone);
    if (slot == contact->phone_count) {
        contact->phone_count++;
    }
    return AB_OK;
}

AbStatus contact_remove_phone(Contact *contact, int index) {
    if (contact == NULL) {
        return AB_ERR_INVALID_ARG;
    }
    if (index < 0 || index >= contact->phone_count) {
        return AB_ERR_NOT_FOUND;
    }

    for (int i = index; i < contact->phone_count - 1; i++) {
        str_copy_safe(contact->phones[i], sizeof(contact->phones[i]), contact->phones[i + 1]);
    }
    contact->phones[contact->phone_count - 1][0] = '\0';
    contact->phone_count--;
    return AB_OK;
}

AbStatus contact_set_email(Contact *contact, int index, const char *email) {
    if (contact == NULL || email == NULL || email[0] == '\0') {
        return AB_ERR_INVALID_ARG;
    }
    if (index < 0 || index >= MAX_EMAILS) {
        return AB_ERR_LIMIT_REACHED;
    }

    int slot = (index >= contact->email_count) ? contact->email_count : index;
    if (slot >= MAX_EMAILS) {
        return AB_ERR_LIMIT_REACHED;
    }

    if (contact_has_email(contact, email, (slot < contact->email_count) ? slot : -1)) {
        return AB_ERR_DUPLICATE;
    }

    str_copy_safe(contact->emails[slot], sizeof(contact->emails[slot]), email);
    if (slot == contact->email_count) {
        contact->email_count++;
    }
    return AB_OK;
}

AbStatus contact_remove_email(Contact *contact, int index) {
    if (contact == NULL) {
        return AB_ERR_INVALID_ARG;
    }
    if (index < 0 || index >= contact->email_count) {
        return AB_ERR_NOT_FOUND;
    }

    for (int i = index; i < contact->email_count - 1; i++) {
        str_copy_safe(contact->emails[i], sizeof(contact->emails[i]), contact->emails[i + 1]);
    }
    contact->emails[contact->email_count - 1][0] = '\0';
    contact->email_count--;
    return AB_OK;
}

bool contact_has_phone(const Contact *contact, const char *phone, int ignore_slot) {
    if (contact == NULL || phone == NULL || phone[0] == '\0') {
        return false;
    }
    for (int i = 0; i < contact->phone_count; i++) {
        if (i == ignore_slot) {
            continue;
        }
        if (strcmp(contact->phones[i], phone) == 0) {
            return true;
        }
    }
    return false;
}

bool contact_has_email(const Contact *contact, const char *email, int ignore_slot) {
    if (contact == NULL || email == NULL || email[0] == '\0') {
        return false;
    }
    for (int i = 0; i < contact->email_count; i++) {
        if (i == ignore_slot) {
            continue;
        }
        if (str_equals_nocase(contact->emails[i], email)) {
            return true;
        }
    }
    return false;
}

bool ab_phone_exists(const AddressBook *book, const char *phone, int ignore_index) {
    if (book == NULL || phone == NULL || phone[0] == '\0') {
        return false;
    }
    for (size_t i = 0; i < book->count; i++) {
        if (ignore_index >= 0 && i == (size_t)ignore_index) {
            continue;
        }
        if (contact_has_phone(&book->contacts[i], phone, -1)) {
            return true;
        }
    }
    return false;
}

bool ab_email_exists(const AddressBook *book, const char *email, int ignore_index) {
    if (book == NULL || email == NULL || email[0] == '\0') {
        return false;
    }
    for (size_t i = 0; i < book->count; i++) {
        if (ignore_index >= 0 && i == (size_t)ignore_index) {
            continue;
        }
        if (contact_has_email(&book->contacts[i], email, -1)) {
            return true;
        }
    }
    return false;
}

AbStatus ab_add_contact(AddressBook *book, const Contact *contact, int *out_serial) {
    if (book == NULL || contact == NULL || contact->name[0] == '\0') {
        return AB_ERR_INVALID_ARG;
    }

    for (int p = 0; p < contact->phone_count; p++) {
        if (ab_phone_exists(book, contact->phones[p], -1)) {
            return AB_ERR_DUPLICATE;
        }
    }
    for (int e = 0; e < contact->email_count; e++) {
        if (ab_email_exists(book, contact->emails[e], -1)) {
            return AB_ERR_DUPLICATE;
        }
    }

    AbStatus status = ab_reserve(book, book->count + 1);
    if (status != AB_OK) {
        return status;
    }

    Contact copy = *contact;
    copy.serial_no = book->next_serial_no++;
    book->contacts[book->count++] = copy;
    book->dirty = true;

    if (out_serial != NULL) {
        *out_serial = copy.serial_no;
    }
    return AB_OK;
}

AbStatus ab_delete_by_index(AddressBook *book, size_t index) {
    if (book == NULL) {
        return AB_ERR_INVALID_ARG;
    }
    if (index >= book->count) {
        return AB_ERR_NOT_FOUND;
    }

    if (index + 1 < book->count) {
        memmove(&book->contacts[index],
                &book->contacts[index + 1],
                (book->count - index - 1) * sizeof(Contact));
    }
    book->count--;
    book->dirty = true;
    return AB_OK;
}

int ab_find_index_by_serial(const AddressBook *book, int serial_no) {
    if (book == NULL || serial_no <= 0) {
        return -1;
    }
    for (size_t i = 0; i < book->count; i++) {
        if (book->contacts[i].serial_no == serial_no) {
            return (int)i;
        }
    }
    return -1;
}

AbStatus ab_delete_by_serial(AddressBook *book, int serial_no) {
    int idx = ab_find_index_by_serial(book, serial_no);
    if (idx < 0) {
        return AB_ERR_NOT_FOUND;
    }
    return ab_delete_by_index(book, (size_t)idx);
}

size_t ab_search(const AddressBook *book, SearchField field, const char *query,
                 size_t *out_indices, size_t max_results) {
    if (book == NULL || query == NULL || query[0] == '\0') {
        return 0;
    }

    int target_serial = -1;
    if (field == SEARCH_BY_SERIAL) {
        if (!parse_int_strict(query, &target_serial) || target_serial <= 0) {
            return 0;
        }
    }

    size_t found = 0;
    for (size_t i = 0; i < book->count; i++) {
        const Contact *c = &book->contacts[i];
        bool matched = false;

        switch (field) {
            case SEARCH_BY_NAME:
                matched = str_contains_nocase(c->name, query);
                break;

            case SEARCH_BY_PHONE:
                for (int p = 0; p < c->phone_count; p++) {
                    if (str_contains_nocase(c->phones[p], query)) {
                        matched = true;
                        break;
                    }
                }
                break;

            case SEARCH_BY_EMAIL:
                for (int e = 0; e < c->email_count; e++) {
                    if (str_contains_nocase(c->emails[e], query)) {
                        matched = true;
                        break;
                    }
                }
                break;

            case SEARCH_BY_SERIAL:
                matched = (c->serial_no == target_serial);
                break;
        }

        if (matched) {
            if (out_indices != NULL && found < max_results) {
                out_indices[found] = i;
            }
            found++;
        }
    }

    return found;
}

static int cmp_serial_tiebreak(const Contact *a, const Contact *b) {
    if (a->serial_no < b->serial_no) {
        return -1;
    }
    if (a->serial_no > b->serial_no) {
        return 1;
    }
    return 0;
}

static int cmp_name_asc(const void *pa, const void *pb) {
    const Contact *a = (const Contact *)pa;
    const Contact *b = (const Contact *)pb;
    int diff = str_compare_nocase(a->name, b->name);
    return (diff != 0) ? diff : cmp_serial_tiebreak(a, b);
}

static int cmp_name_desc(const void *pa, const void *pb) {
    const Contact *a = (const Contact *)pa;
    const Contact *b = (const Contact *)pb;
    int diff = str_compare_nocase(b->name, a->name);
    return (diff != 0) ? diff : cmp_serial_tiebreak(a, b);
}

static int cmp_serial_asc(const void *pa, const void *pb) {
    const Contact *a = (const Contact *)pa;
    const Contact *b = (const Contact *)pb;
    return cmp_serial_tiebreak(a, b);
}

static int cmp_email_asc(const void *pa, const void *pb) {
    const Contact *a = (const Contact *)pa;
    const Contact *b = (const Contact *)pb;
    const char *ea = (a->email_count > 0) ? a->emails[0] : "";
    const char *eb = (b->email_count > 0) ? b->emails[0] : "";

    /* Place contacts with emails ahead of contacts without emails. */
    if (ea[0] == '\0' && eb[0] != '\0') {
        return 1;
    }
    if (ea[0] != '\0' && eb[0] == '\0') {
        return -1;
    }

    int diff = str_compare_nocase(ea, eb);
    return (diff != 0) ? diff : cmp_name_asc(pa, pb);
}

void ab_sort(AddressBook *book, SortField field) {
    if (book == NULL || book->count < 2) {
        return;
    }

    int (*cmp)(const void *, const void *) = NULL;
    switch (field) {
        case SORT_BY_NAME_ASC:
            cmp = cmp_name_asc;
            break;
        case SORT_BY_NAME_DESC:
            cmp = cmp_name_desc;
            break;
        case SORT_BY_SERIAL_ASC:
            cmp = cmp_serial_asc;
            break;
        case SORT_BY_EMAIL_ASC:
            cmp = cmp_email_asc;
            break;
        default:
            return;
    }

    int *before_order = malloc(book->count * sizeof(int));
    if (before_order != NULL) {
        for (size_t i = 0; i < book->count; i++) {
            before_order[i] = book->contacts[i].serial_no;
        }
    }

    qsort(book->contacts, book->count, sizeof(Contact), cmp);

    if (before_order != NULL) {
        for (size_t i = 0; i < book->count; i++) {
            if (before_order[i] != book->contacts[i].serial_no) {
                book->dirty = true;
                break;
            }
        }
        free(before_order);
    } else {
        book->dirty = true;
    }
}
