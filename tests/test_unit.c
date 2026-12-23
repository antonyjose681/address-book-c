#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "address_book.h"
#include "storage.h"
#include "utils.h"
#include "validation.h"

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(expr)                                                                 \
    do {                                                                                  \
        if (!(expr)) {                                                                    \
            fprintf(stderr, "  FAIL %s:%d: expected true: %s\n", __FILE__, __LINE__, #expr); \
            return 1;                                                                     \
        }                                                                                 \
    } while (0)

#define ASSERT_EQ(actual, expected)                                                       \
    do {                                                                                  \
        long long _a = (long long)(actual);                                               \
        long long _e = (long long)(expected);                                             \
        if (_a != _e) {                                                                   \
            fprintf(stderr, "  FAIL %s:%d: %s == %lld, expected %lld\n",                  \
                    __FILE__, __LINE__, #actual, _a, _e);                                 \
            return 1;                                                                     \
        }                                                                                 \
    } while (0)

#define ASSERT_STR_EQ(actual, expected)                                                   \
    do {                                                                                  \
        const char *_a = (actual);                                                        \
        const char *_e = (expected);                                                      \
        if (strcmp(_a, _e) != 0) {                                                        \
            fprintf(stderr, "  FAIL %s:%d: \"%s\" != \"%s\"\n",                           \
                    __FILE__, __LINE__, _a, _e);                                          \
            return 1;                                                                     \
        }                                                                                 \
    } while (0)

#define RUN_TEST(fn)                                                                      \
    do {                                                                                  \
        tests_run++;                                                                      \
        if (fn() == 0) {                                                                  \
            printf("[PASS] %s\n", #fn);                                                   \
        } else {                                                                          \
            printf("[FAIL] %s\n", #fn);                                                   \
            tests_failed++;                                                               \
        }                                                                                 \
    } while (0)

static int test_utils_string_and_int(void) {
    char buf[32] = "   Hello World \t\n";
    str_trim(buf);
    ASSERT_STR_EQ(buf, "Hello World");

    str_to_lower(buf);
    ASSERT_STR_EQ(buf, "hello world");

    ASSERT_TRUE(str_equals_nocase("Alice", "aLiCe"));
    ASSERT_TRUE(!str_equals_nocase("Alice", "Bob"));
    ASSERT_TRUE(str_contains_nocase("Dr. Mary-Jane O'Connor", "mary-jane"));
    ASSERT_TRUE(!str_contains_nocase("Short", "longerstring"));

    int parsed = 0;
    ASSERT_TRUE(parse_int_strict("  42  ", &parsed));
    ASSERT_EQ(parsed, 42);
    ASSERT_TRUE(parse_int_strict("-7", &parsed));
    ASSERT_EQ(parsed, -7);
    ASSERT_TRUE(!parse_int_strict("12abc", &parsed));
    ASSERT_TRUE(!parse_int_strict("", &parsed));
    ASSERT_TRUE(!parse_int_strict("999999999999999999999", &parsed));
    return 0;
}

static int test_validation_name(void) {
    char out[MAX_NAME_LEN];

    ASSERT_EQ(validate_and_normalize_name("  Dr. Mary-Jane O'Connor  ", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "Dr. Mary-Jane O'Connor");

    ASSERT_EQ(validate_and_normalize_name("", out, sizeof(out)), VAL_ERR_EMPTY);
    ASSERT_EQ(validate_and_normalize_name("    ", out, sizeof(out)), VAL_ERR_EMPTY);
    ASSERT_EQ(validate_and_normalize_name("John123", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    ASSERT_EQ(validate_and_normalize_name("Doe, John", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    ASSERT_EQ(validate_and_normalize_name("---", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    return 0;
}

static int test_validation_phone(void) {
    char out[MAX_PHONE_LEN];

    ASSERT_EQ(validate_and_normalize_phone("1234567890", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "1234567890");

    /* 11-digit STD format from specification */
    ASSERT_EQ(validate_and_normalize_phone("080-4128-9576", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "08041289576");

    /* International format */
    ASSERT_EQ(validate_and_normalize_phone("+91 (987) 654-3210", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "+919876543210");

    ASSERT_EQ(validate_and_normalize_phone("", out, sizeof(out)), VAL_ERR_EMPTY);
    ASSERT_EQ(validate_and_normalize_phone("12345", out, sizeof(out)), VAL_ERR_PHONE_LENGTH);
    ASSERT_EQ(validate_and_normalize_phone("1234567890123456", out, sizeof(out)), VAL_ERR_PHONE_LENGTH);
    ASSERT_EQ(validate_and_normalize_phone("12345abcde", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    ASSERT_EQ(validate_and_normalize_phone("123+4567890", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    return 0;
}

static int test_validation_email(void) {
    char out[MAX_EMAIL_LEN];

    ASSERT_EQ(validate_and_normalize_email("  Alice.Smith@Example.ORG  ", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "alice.smith@example.org");

    ASSERT_EQ(validate_and_normalize_email("user+tag@sub.company.co.in", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "user+tag@sub.company.co.in");

    ASSERT_EQ(validate_and_normalize_email("grace@service.io", out, sizeof(out)), VAL_OK);
    ASSERT_STR_EQ(out, "grace@service.io");

    ASSERT_EQ(validate_and_normalize_email("", out, sizeof(out)), VAL_ERR_EMPTY);
    ASSERT_EQ(validate_and_normalize_email("no-at-symbol.com", out, sizeof(out)), VAL_ERR_EMAIL_FORMAT);
    ASSERT_EQ(validate_and_normalize_email("a@@b.com", out, sizeof(out)), VAL_ERR_EMAIL_FORMAT);
    ASSERT_EQ(validate_and_normalize_email(".start@domain.com", out, sizeof(out)), VAL_ERR_EMAIL_FORMAT);
    ASSERT_EQ(validate_and_normalize_email("a..b@domain.com", out, sizeof(out)), VAL_ERR_EMAIL_FORMAT);
    ASSERT_EQ(validate_and_normalize_email("user@localhost", out, sizeof(out)), VAL_ERR_EMAIL_DOMAIN);
    ASSERT_EQ(validate_and_normalize_email("user@domain.c", out, sizeof(out)), VAL_ERR_EMAIL_DOMAIN);
    ASSERT_EQ(validate_and_normalize_email("user@-bad.com", out, sizeof(out)), VAL_ERR_EMAIL_DOMAIN);
    ASSERT_EQ(validate_and_normalize_email("user,name@domain.com", out, sizeof(out)), VAL_ERR_INVALID_CHARS);
    return 0;
}

static int test_dynamic_growth_beyond_100(void) {
    AddressBook book;
    ASSERT_EQ(ab_init(&book, "build/tmp_growth.csv"), AB_OK);

    for (int i = 0; i < 150; i++) {
        Contact c;
        contact_init(&c);
        snprintf(c.name, sizeof(c.name), "Contact %c%c", 'A' + (i / 26), 'A' + (i % 26));

        char phone[32];
        snprintf(phone, sizeof(phone), "900000%04d", i);
        ASSERT_EQ(contact_set_phone(&c, 0, phone), AB_OK);

        char email[64];
        snprintf(email, sizeof(email), "user%d@example.org", i);
        ASSERT_EQ(contact_set_email(&c, 0, email), AB_OK);

        int serial = 0;
        ASSERT_EQ(ab_add_contact(&book, &c, &serial), AB_OK);
        ASSERT_EQ(serial, i + 1);
    }

    ASSERT_EQ(book.count, 150);
    ASSERT_TRUE(book.capacity >= 150);
    ASSERT_EQ(book.contacts[149].serial_no, 150);

    ab_destroy(&book);
    return 0;
}

static int test_multi_phone_and_email_slots(void) {
    Contact c;
    contact_init(&c);
    ASSERT_EQ(contact_set_name(&c, "Multi Field"), AB_OK);

    for (int i = 0; i < MAX_PHONES; i++) {
        char p[32];
        snprintf(p, sizeof(p), "100000000%d", i);
        ASSERT_EQ(contact_set_phone(&c, i, p), AB_OK);
    }
    ASSERT_EQ(c.phone_count, MAX_PHONES);
    ASSERT_EQ(contact_set_phone(&c, MAX_PHONES, "9999999999"), AB_ERR_LIMIT_REACHED);
    ASSERT_EQ(contact_set_phone(&c, 2, "1000000000"), AB_ERR_DUPLICATE);

    /* Removing middle phone shifts remaining entries densely */
    ASSERT_EQ(contact_remove_phone(&c, 1), AB_OK);
    ASSERT_EQ(c.phone_count, MAX_PHONES - 1);
    ASSERT_STR_EQ(c.phones[1], "1000000002");

    for (int i = 0; i < MAX_EMAILS; i++) {
        char e[MAX_EMAIL_LEN];
        snprintf(e, sizeof(e), "slot%d@domain.net", i);
        ASSERT_EQ(contact_set_email(&c, i, e), AB_OK);
    }
    ASSERT_EQ(c.email_count, MAX_EMAILS);
    ASSERT_EQ(contact_set_email(&c, MAX_EMAILS, "extra@domain.net"), AB_ERR_LIMIT_REACHED);
    ASSERT_EQ(contact_set_email(&c, 0, "SLOT2@DOMAIN.NET"), AB_ERR_DUPLICATE);

    ASSERT_EQ(contact_remove_email(&c, 0), AB_OK);
    ASSERT_EQ(c.email_count, MAX_EMAILS - 1);
    ASSERT_STR_EQ(c.emails[0], "slot1@domain.net");
    return 0;
}

static int test_duplicate_enforcement_across_book(void) {
    AddressBook book;
    ASSERT_EQ(ab_init(&book, "build/tmp_dup.csv"), AB_OK);

    Contact a;
    contact_init(&a);
    contact_set_name(&a, "Alice");
    contact_set_phone(&a, 0, "1234567890");
    contact_set_email(&a, 0, "alice@example.com");
    ASSERT_EQ(ab_add_contact(&book, &a, NULL), AB_OK);

    Contact dup_phone;
    contact_init(&dup_phone);
    contact_set_name(&dup_phone, "Bob");
    contact_set_phone(&dup_phone, 0, "1234567890");
    ASSERT_EQ(ab_add_contact(&book, &dup_phone, NULL), AB_ERR_DUPLICATE);

    Contact dup_email;
    contact_init(&dup_email);
    contact_set_name(&dup_email, "Carol");
    contact_set_email(&dup_email, 0, "ALICE@EXAMPLE.COM");
    ASSERT_EQ(ab_add_contact(&book, &dup_email, NULL), AB_ERR_DUPLICATE);

    ASSERT_EQ(book.count, 1);
    ab_destroy(&book);
    return 0;
}

static int test_search_delete_and_sort(void) {
    AddressBook book;
    ASSERT_EQ(ab_init(&book, "build/tmp_ops.csv"), AB_OK);

    Contact c1, c2, c3;
    contact_init(&c1);
    contact_set_name(&c1, "Zara Khan");
    contact_set_phone(&c1, 0, "08041289576");
    contact_set_phone(&c1, 1, "08095666333");
    contact_set_email(&c1, 0, "zara@work.io");

    contact_init(&c2);
    contact_set_name(&c2, "Adam West");
    contact_set_phone(&c2, 0, "9998887776");
    /* No email on c2 to test email sorting & optional email */

    contact_init(&c3);
    contact_set_name(&c3, "Maya Lin");
    contact_set_phone(&c3, 0, "1112223334");
    contact_set_email(&c3, 0, "maya@company.org");
    contact_set_email(&c3, 1, "maya.alt@example.com");

    int s1 = 0, s2 = 0, s3 = 0;
    ASSERT_EQ(ab_add_contact(&book, &c1, &s1), AB_OK);
    ASSERT_EQ(ab_add_contact(&book, &c2, &s2), AB_OK);
    ASSERT_EQ(ab_add_contact(&book, &c3, &s3), AB_OK);

    size_t matches[8];
    ASSERT_EQ(ab_search(&book, SEARCH_BY_NAME, "maya", matches, 8), 1);
    ASSERT_EQ(book.contacts[matches[0]].serial_no, s3);

    /* Search secondary phone & secondary email */
    ASSERT_EQ(ab_search(&book, SEARCH_BY_PHONE, "95666333", matches, 8), 1);
    ASSERT_EQ(book.contacts[matches[0]].serial_no, s1);

    ASSERT_EQ(ab_search(&book, SEARCH_BY_EMAIL, "MAYA.ALT", matches, 8), 1);
    ASSERT_EQ(book.contacts[matches[0]].serial_no, s3);

    ASSERT_EQ(ab_search(&book, SEARCH_BY_SERIAL, "2", matches, 8), 1);
    ASSERT_EQ(book.contacts[matches[0]].serial_no, s2);
    ASSERT_EQ(ab_search(&book, SEARCH_BY_SERIAL, "abc", matches, 8), 0);

    /* Sort A-Z */
    ab_sort(&book, SORT_BY_NAME_ASC);
    ASSERT_STR_EQ(book.contacts[0].name, "Adam West");
    ASSERT_STR_EQ(book.contacts[1].name, "Maya Lin");
    ASSERT_STR_EQ(book.contacts[2].name, "Zara Khan");

    /* Sort by Email A-Z (empty email goes last) */
    ab_sort(&book, SORT_BY_EMAIL_ASC);
    ASSERT_STR_EQ(book.contacts[0].name, "Maya Lin");
    ASSERT_STR_EQ(book.contacts[1].name, "Zara Khan");
    ASSERT_STR_EQ(book.contacts[2].name, "Adam West");

    /* Delete by serial */
    ASSERT_EQ(ab_delete_by_serial(&book, s2), AB_OK);
    ASSERT_EQ(book.count, 2);
    ASSERT_EQ(ab_find_index_by_serial(&book, s2), -1);

    ab_destroy(&book);
    return 0;
}

static int test_storage_roundtrip_and_compat(void) {
    const char *path = "build/test_roundtrip.csv";
    remove(path);

    AddressBook writer;
    ASSERT_EQ(ab_init(&writer, path), AB_OK);

    bool created_fresh = false;
    ASSERT_EQ(storage_load(&writer, &created_fresh), AB_OK);
    ASSERT_TRUE(created_fresh);

    Contact c1;
    contact_init(&c1);
    contact_set_name(&c1, "Jayakumar");
    contact_set_phone(&c1, 0, "08041289576");
    contact_set_phone(&c1, 1, "08095666333");
    contact_set_email(&c1, 0, "b.jayakumar@emertxe.com");
    contact_set_email(&c1, 1, "jaya@personal.org");
    ASSERT_EQ(ab_add_contact(&writer, &c1, NULL), AB_OK);

    Contact c2;
    contact_init(&c2);
    contact_set_name(&c2, "Only Name");
    ASSERT_EQ(ab_add_contact(&writer, &c2, NULL), AB_OK);

    ASSERT_TRUE(writer.dirty);
    ASSERT_EQ(storage_save(&writer), AB_OK);
    ASSERT_TRUE(!writer.dirty);
    ab_destroy(&writer);

    /* Reload and verify every field */
    AddressBook reader;
    ASSERT_EQ(ab_init(&reader, path), AB_OK);
    ASSERT_EQ(storage_load(&reader, &created_fresh), AB_OK);
    ASSERT_TRUE(!created_fresh);
    ASSERT_TRUE(!reader.dirty);
    ASSERT_EQ(reader.count, 2);
    ASSERT_STR_EQ(reader.contacts[0].name, "Jayakumar");
    ASSERT_EQ(reader.contacts[0].phone_count, 2);
    ASSERT_STR_EQ(reader.contacts[0].phones[1], "08095666333");
    ASSERT_EQ(reader.contacts[0].email_count, 2);
    ASSERT_STR_EQ(reader.contacts[0].emails[1], "jaya@personal.org");
    ASSERT_STR_EQ(reader.contacts[1].name, "Only Name");
    ASSERT_EQ(reader.contacts[1].phone_count, 0);
    ASSERT_EQ(reader.contacts[1].email_count, 0);
    ab_destroy(&reader);
    remove(path);

    /* Test legacy 3-column CSV with Windows CRLF line endings */
    const char *legacy_path = "build/test_legacy_crlf.csv";
    FILE *fp = fopen(legacy_path, "wb");
    ASSERT_TRUE(fp != NULL);
    fputs("John Doe,1234567890,John@Example.COM\r\n", fp);
    fputs("Emma Wilson,2223334444,emma.wilson@domain.org\r\n", fp);
    fclose(fp);

    AddressBook legacy;
    ASSERT_EQ(ab_init(&legacy, legacy_path), AB_OK);
    ASSERT_EQ(storage_load(&legacy, NULL), AB_OK);
    ASSERT_EQ(legacy.count, 2);
    ASSERT_STR_EQ(legacy.contacts[0].emails[0], "john@example.com");
    ASSERT_STR_EQ(legacy.contacts[1].emails[0], "emma.wilson@domain.org");
    ab_destroy(&legacy);
    remove(legacy_path);

    /* Test count-prefixed 11-column CSV (spec Fig 5.31) */
    const char *spec_path = "build/test_spec_csv.csv";
    fp = fopen(spec_path, "wb");
    ASSERT_TRUE(fp != NULL);
    fputs("1\r\n", fp);
    fputs("Jayakumar,08041289576,08095666333,,,,b.jayakumar@emertxe.com,,,,\r\n", fp);
    fclose(fp);

    AddressBook spec;
    ASSERT_EQ(ab_init(&spec, spec_path), AB_OK);
    ASSERT_EQ(storage_load(&spec, NULL), AB_OK);
    ASSERT_EQ(spec.count, 1);
    ASSERT_STR_EQ(spec.contacts[0].name, "Jayakumar");
    ASSERT_EQ(spec.contacts[0].phone_count, 2);
    ASSERT_EQ(spec.contacts[0].email_count, 1);
    ASSERT_STR_EQ(spec.contacts[0].emails[0], "b.jayakumar@emertxe.com");
    ab_destroy(&spec);
    remove(spec_path);

    return 0;
}

int main(void) {
    printf("Running Address Book unit tests...\n");
    RUN_TEST(test_utils_string_and_int);
    RUN_TEST(test_validation_name);
    RUN_TEST(test_validation_phone);
    RUN_TEST(test_validation_email);
    RUN_TEST(test_dynamic_growth_beyond_100);
    RUN_TEST(test_multi_phone_and_email_slots);
    RUN_TEST(test_duplicate_enforcement_across_book);
    RUN_TEST(test_search_delete_and_sort);
    RUN_TEST(test_storage_roundtrip_and_compat);

    printf("\nSummary: %d/%d tests passed.\n", tests_run - tests_failed, tests_run);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
