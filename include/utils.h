#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stddef.h>

/* Copies src into dst safely, always NUL-terminating if dst_size > 0. */
void str_copy_safe(char *dst, size_t dst_size, const char *src);

/* Trims leading and trailing ASCII whitespace in place. */
void str_trim(char *str);

/* Converts ASCII letters in str to lowercase in place. */
void str_to_lower(char *str);

/* Portable case-insensitive string equality check. */
bool str_equals_nocase(const char *a, const char *b);

/* Portable case-insensitive string comparison (like strcasecmp). */
int str_compare_nocase(const char *a, const char *b);

/* Portable case-insensitive substring search (like strcasestr). */
bool str_contains_nocase(const char *haystack, const char *needle);

/* Parses a base-10 integer strictly (no trailing junk). Returns true on success. */
bool parse_int_strict(const char *str, int *out);

#endif /* UTILS_H */
