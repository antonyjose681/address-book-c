#ifndef VALIDATION_H
#define VALIDATION_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    VAL_OK = 0,
    VAL_ERR_EMPTY,
    VAL_ERR_TOO_LONG,
    VAL_ERR_INVALID_CHARS,
    VAL_ERR_PHONE_LENGTH,
    VAL_ERR_EMAIL_FORMAT,
    VAL_ERR_EMAIL_DOMAIN
} ValidationError;

/*
 * Validates and normalizes a contact name (trims outer spaces).
 * Allows letters, spaces, hyphens, apostrophes, and periods; must contain >= 1 letter.
 */
ValidationError validate_and_normalize_name(const char *input, char *out, size_t out_size);

/*
 * Validates and normalizes a phone number (strips spaces/hyphens).
 * Accepts optional leading '+' followed by 10 to 15 digits.
 */
ValidationError validate_and_normalize_phone(const char *input, char *out, size_t out_size);

/*
 * Validates and normalizes an email address (trims spaces, lowercases).
 * Checks local@domain.tld format with valid characters and TLD length >= 2.
 */
ValidationError validate_and_normalize_email(const char *input, char *out, size_t out_size);

/* Returns a clear, human-readable error message for a ValidationError. */
const char *validation_error_message(ValidationError err);

#endif /* VALIDATION_H */
