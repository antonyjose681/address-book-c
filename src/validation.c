#include "validation.h"

#include <ctype.h>
#include <string.h>

#include "address_book.h"
#include "utils.h"

ValidationError validate_and_normalize_name(const char *input, char *out, size_t out_size) {
    if (input == NULL || out == NULL || out_size == 0) {
        return VAL_ERR_EMPTY;
    }

    const char *start = input;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    size_t len = strlen(start);
    while (len > 0 && isspace((unsigned char)start[len - 1])) {
        len--;
    }

    if (len == 0) {
        return VAL_ERR_EMPTY;
    }
    if (len >= MAX_NAME_LEN || len >= out_size) {
        return VAL_ERR_TOO_LONG;
    }

    bool has_alpha = false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)start[i];
        if (isalpha(c)) {
            has_alpha = true;
        } else if (c == ' ' || c == '-' || c == '\'' || c == '.') {
            continue;
        } else {
            return VAL_ERR_INVALID_CHARS;
        }
    }

    if (!has_alpha) {
        return VAL_ERR_INVALID_CHARS;
    }

    memcpy(out, start, len);
    out[len] = '\0';
    return VAL_OK;
}

ValidationError validate_and_normalize_phone(const char *input, char *out, size_t out_size) {
    if (input == NULL || out == NULL || out_size == 0) {
        return VAL_ERR_EMPTY;
    }

    char normalized[MAX_PHONE_LEN + 16];
    size_t pos = 0;

    for (size_t i = 0; input[i] != '\0'; i++) {
        unsigned char c = (unsigned char)input[i];
        if (isspace(c) || c == '-' || c == '(' || c == ')') {
            continue;
        }
        if (c == '+' && pos == 0) {
            normalized[pos++] = '+';
            continue;
        }
        if (!isdigit(c)) {
            return VAL_ERR_INVALID_CHARS;
        }
        if (pos >= sizeof(normalized) - 1) {
            return VAL_ERR_TOO_LONG;
        }
        normalized[pos++] = (char)c;
    }
    normalized[pos] = '\0';

    if (pos == 0 || (pos == 1 && normalized[0] == '+')) {
        return VAL_ERR_EMPTY;
    }

    size_t digit_count = (normalized[0] == '+') ? (pos - 1) : pos;
    if (digit_count < 10 || digit_count > 15) {
        return VAL_ERR_PHONE_LENGTH;
    }

    if (pos >= MAX_PHONE_LEN || pos >= out_size) {
        return VAL_ERR_TOO_LONG;
    }

    memcpy(out, normalized, pos + 1);
    return VAL_OK;
}

ValidationError validate_and_normalize_email(const char *input, char *out, size_t out_size) {
    if (input == NULL || out == NULL || out_size == 0) {
        return VAL_ERR_EMPTY;
    }

    const char *start = input;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    size_t len = strlen(start);
    while (len > 0 && isspace((unsigned char)start[len - 1])) {
        len--;
    }

    if (len == 0) {
        return VAL_ERR_EMPTY;
    }
    if (len >= MAX_EMAIL_LEN || len >= out_size) {
        return VAL_ERR_TOO_LONG;
    }

    char buf[MAX_EMAIL_LEN];
    memcpy(buf, start, len);
    buf[len] = '\0';
    str_to_lower(buf);

    /* Locate single '@' and verify no forbidden whitespace/control/comma chars. */
    int at_index = -1;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (isspace(c) || iscntrl(c) || c == ',') {
            return VAL_ERR_INVALID_CHARS;
        }
        if (c == '@') {
            if (at_index != -1) {
                return VAL_ERR_EMAIL_FORMAT;
            }
            at_index = (int)i;
        }
    }

    if (at_index <= 0 || (size_t)at_index >= len - 1) {
        return VAL_ERR_EMAIL_FORMAT;
    }

    /* Validate local part (before '@'). */
    size_t local_len = (size_t)at_index;
    if (buf[0] == '.' || buf[local_len - 1] == '.') {
        return VAL_ERR_EMAIL_FORMAT;
    }
    for (size_t i = 0; i < local_len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (!(isalnum(c) || c == '.' || c == '_' || c == '-' || c == '+' || c == '%')) {
            return VAL_ERR_INVALID_CHARS;
        }
        if (c == '.' && i + 1 < local_len && buf[i + 1] == '.') {
            return VAL_ERR_EMAIL_FORMAT;
        }
    }

    /* Validate domain part (after '@'). */
    const char *domain = buf + local_len + 1;
    size_t domain_len = len - local_len - 1;
    if (domain_len < 3 || domain[0] == '.' || domain[domain_len - 1] == '.' ||
        domain[0] == '-' || domain[domain_len - 1] == '-') {
        return VAL_ERR_EMAIL_DOMAIN;
    }

    size_t dot_count = 0;
    size_t label_start = 0;
    size_t last_dot = 0;

    for (size_t i = 0; i <= domain_len; i++) {
        if (i == domain_len || domain[i] == '.') {
            size_t label_len = i - label_start;
            if (label_len == 0) {
                return VAL_ERR_EMAIL_DOMAIN;
            }
            if (!isalnum((unsigned char)domain[label_start]) ||
                !isalnum((unsigned char)domain[i - 1])) {
                return VAL_ERR_EMAIL_DOMAIN;
            }
            if (i < domain_len) {
                dot_count++;
                last_dot = i;
            }
            label_start = i + 1;
        } else {
            unsigned char c = (unsigned char)domain[i];
            if (!(isalnum(c) || c == '-')) {
                return VAL_ERR_EMAIL_DOMAIN;
            }
        }
    }

    if (dot_count == 0) {
        return VAL_ERR_EMAIL_DOMAIN;
    }

    /* TLD (after final dot) must be at least 2 alphabetic characters. */
    const char *tld = domain + last_dot + 1;
    size_t tld_len = domain_len - last_dot - 1;
    if (tld_len < 2) {
        return VAL_ERR_EMAIL_DOMAIN;
    }
    for (size_t i = 0; i < tld_len; i++) {
        if (!isalpha((unsigned char)tld[i])) {
            return VAL_ERR_EMAIL_DOMAIN;
        }
    }

    memcpy(out, buf, len + 1);
    return VAL_OK;
}

const char *validation_error_message(ValidationError err) {
    switch (err) {
        case VAL_OK:
            return "Valid.";
        case VAL_ERR_EMPTY:
            return "Input cannot be empty.";
        case VAL_ERR_TOO_LONG:
            return "Input exceeds the maximum allowed length.";
        case VAL_ERR_INVALID_CHARS:
            return "Input contains invalid characters.";
        case VAL_ERR_PHONE_LENGTH:
            return "Phone number must contain 10 to 15 digits (optional leading '+').";
        case VAL_ERR_EMAIL_FORMAT:
            return "Invalid email format (expected user@domain.tld).";
        case VAL_ERR_EMAIL_DOMAIN:
            return "Invalid email domain or TLD (e.g., example.com, company.org, domain.co.in).";
        default:
            return "Invalid input.";
    }
}
