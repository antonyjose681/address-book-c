#ifndef ADDRESS_BOOK_H
#define ADDRESS_BOOK_H

#include <stdbool.h>
#include <stddef.h>

#define AB_VERSION          "1.0.0"
#define AB_DEFAULT_DB_PATH  "data/contacts.csv"

#define MAX_NAME_LEN        64
#define MAX_PHONE_LEN       20
#define MAX_EMAIL_LEN       64
#define MAX_PHONES          5
#define MAX_EMAILS          5
#define MAX_PATH_LEN        512
#define CONTACTS_PER_PAGE   5

typedef enum {
    AB_OK = 0,
    AB_ERR_INVALID_ARG,
    AB_ERR_NOMEM,
    AB_ERR_NOT_FOUND,
    AB_ERR_DUPLICATE,
    AB_ERR_LIMIT_REACHED,
    AB_ERR_IO
} AbStatus;

typedef enum {
    SEARCH_BY_NAME = 1,
    SEARCH_BY_PHONE,
    SEARCH_BY_EMAIL,
    SEARCH_BY_SERIAL
} SearchField;

typedef enum {
    SORT_BY_NAME_ASC = 1,
    SORT_BY_NAME_DESC,
    SORT_BY_SERIAL_ASC,
    SORT_BY_EMAIL_ASC
} SortField;

typedef struct {
    int serial_no;
    char name[MAX_NAME_LEN];
    char phones[MAX_PHONES][MAX_PHONE_LEN];
    int phone_count;
    char emails[MAX_EMAILS][MAX_EMAIL_LEN];
    int email_count;
} Contact;

typedef struct {
    Contact *contacts;
    size_t count;
    size_t capacity;
    int next_serial_no;
    bool dirty;
    char file_path[MAX_PATH_LEN];
} AddressBook;

/* Lifecycle */
AbStatus ab_init(AddressBook *book, const char *file_path);
void ab_destroy(AddressBook *book);
AbStatus ab_reserve(AddressBook *book, size_t min_capacity);

/* Contact initialization & field helpers */
void contact_init(Contact *contact);
AbStatus contact_set_name(Contact *contact, const char *name);
AbStatus contact_set_phone(Contact *contact, int index, const char *phone);
AbStatus contact_remove_phone(Contact *contact, int index);
AbStatus contact_set_email(Contact *contact, int index, const char *email);
AbStatus contact_remove_email(Contact *contact, int index);

/* CRUD & query operations */
AbStatus ab_add_contact(AddressBook *book, const Contact *contact, int *out_serial);
AbStatus ab_delete_by_index(AddressBook *book, size_t index);
AbStatus ab_delete_by_serial(AddressBook *book, int serial_no);
int ab_find_index_by_serial(const AddressBook *book, int serial_no);

/* Returns count of matching indices written to out_indices (up to max_results). */
size_t ab_search(const AddressBook *book, SearchField field, const char *query,
                 size_t *out_indices, size_t max_results);

/* Duplicate checks across the address book (pass ignore_index = -1 when adding). */
bool ab_phone_exists(const AddressBook *book, const char *phone, int ignore_index);
bool ab_email_exists(const AddressBook *book, const char *email, int ignore_index);

/* Duplicate checks within a single contact (pass ignore_slot = -1 when appending). */
bool contact_has_phone(const Contact *contact, const char *phone, int ignore_slot);
bool contact_has_email(const Contact *contact, const char *email, int ignore_slot);

/* Sorting */
void ab_sort(AddressBook *book, SortField field);

#endif /* ADDRESS_BOOK_H */
