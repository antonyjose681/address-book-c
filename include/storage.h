#ifndef STORAGE_H
#define STORAGE_H

#include "address_book.h"

/*
 * Loads contacts from book->file_path into book.
 * Supports:
 *   1. Standard 11-column CSV with header (name,phone1..5,email1..5)
 *   2. Count-prefixed 11-column CSV (first line = contact count)
 *   3. Legacy 3-column CSV (name,phone,email)
 * Handles both LF (\n) and Windows CRLF (\r\n) line endings.
 * Returns AB_OK if loaded or if file does not exist yet (sets *created_fresh = true).
 */
AbStatus storage_load(AddressBook *book, bool *created_fresh);

/*
 * Atomically saves all contacts to book->file_path in 11-column CSV format.
 * Clears book->dirty on success.
 */
AbStatus storage_save(AddressBook *book);

#endif /* STORAGE_H */
