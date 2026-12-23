# Architecture & Design

## Module Overview

The codebase is organized into cleanly decoupled C11 modules with clear ownership boundaries:

| Module | Header | Source | Responsibility |
| --- | --- | --- | --- |
| Entry Point | — | `src/main.c` | CLI flag parsing (`--file`, `--help`, `--version`), lifecycle startup/teardown |
| Interactive UI | `include/ui.h` | `src/ui.c` | Safe `fgets`-based console input, menus, paginated ASCII tables, unsaved-exit confirmation |
| Domain Core | `include/address_book.h` | `src/address_book.c` | Dynamic contact array (`realloc`), CRUD, duplicate detection, multi-field search, `qsort` sorting |
| Persistence | `include/storage.h` | `src/storage.c` | Atomic CSV write (`.tmp` + `rename`), CRLF-tolerant parser, multi-format CSV compatibility |
| Validation | `include/validation.h` | `src/validation.c` | Normalization & strict validation for names, phone numbers (10–15 digits / `+`), and emails |
| Utilities | `include/utils.h` | `src/utils.c` | Portable safe string copying, trimming, case-insensitive search/compare, strict integer parsing |

## Module Dependencies

```mermaid
flowchart TD
    main["src/main.c"] --> ui["src/ui.c"]
    main --> storage["src/storage.c"]
    main --> ab["src/address_book.c"]
    ui --> ab
    ui --> storage
    ui --> validation["src/validation.c"]
    ui --> utils["src/utils.c"]
    storage --> ab
    storage --> utils
    ab --> utils
    validation --> utils
```

## Memory Management

- `AddressBook` stores contacts in a heap-allocated dynamic array (`Contact *contacts`) managed by `ab_init()`, `ab_reserve()`, and `ab_destroy()`.
- Capacity begins at 16 entries on first allocation and doubles geometrically (`16 -> 32 -> 64 -> ...`), with overflow guards before multiplying by `sizeof(Contact)`.
- `realloc()` results are stored in a temporary pointer before updating `book->contacts`, preventing leaks on allocation failure.
- Search and listing buffers in `src/ui.c` are allocated dynamically for `book->count` and freed immediately after use.

## CSV Storage Compatibility

`storage_save()` writes a standard 11-column CSV file atomically (write to `<file>.tmp`, flush/verify, rename):

```csv
name,phone1,phone2,phone3,phone4,phone5,email1,email2,email3,email4,email5
```

`storage_load()` transparently parses:
1. Standard 11-column CSV with header row.
2. Count-prefixed 11-column CSV (first line is an integer contact count).
3. Legacy 3-column CSV (`name,phone,email`), including Windows CRLF (`\r\n`) line endings.
