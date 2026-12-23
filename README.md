# Address Book (C11 CLI)

A modular, memory-safe, console-based **Address Book** application written in **ISO C11**, built with dynamic memory allocation, multi-phone and multi-email contact records, paginated browsing, sorting, atomic CSV persistence, and automated unit + CLI integration testing.

[![CI](https://github.com/antonyjose681/address-book-c/actions/workflows/ci.yml/badge.svg)](https://github.com/antonyjose681/address-book-c/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/language-C11-blue.svg)
![Build](https://img.shields.io/badge/build-Makefile-brightgreen.svg)
![Sanitizers](https://img.shields.io/badge/verified-ASan%20%2B%20UBSan-success.svg)
![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)

---

## Features

- **Dynamic Contact Storage**: Heap-allocated contact list that grows automatically via `realloc` (no fixed 100-contact ceiling).
- **Multiple Phone Numbers & Emails**: Store up to **5 phone numbers** and **5 email IDs** per contact, with add, edit, and remove-on-empty-Enter support.
- **Full CRUD Workflows**:
  - **Add Contact**: Interactive draft card with optional phone/email fields and real-time validation.
  - **Search Contacts**: Case-insensitive partial search by **Name**, **Phone No**, **Email ID**, or exact **Serial No (`S.No`)**.
  - **Edit Contact**: Search, select by `S.No`, and update Name, Phone slots, or Email slots individually.
  - **Delete Contact**: Search, select by `S.No`, inspect details, and confirm deletion.
- **Paginated Contact Listing**: Page-wise table view (`[n]` Next, `[p]` Previous, `[q]` Back) with cleanly aligned stacked multi-phone and multi-email rows.
- **Sorting**: In-place sorting via `qsort` by Name (`A-Z` / `Z-A`), Serial No, or Primary Email (`A-Z`).
- **Robust Validation & Normalization**:
  - **Names**: Trims outer spaces; accepts letters, spaces, hyphens, apostrophes, and periods.
  - **Phones**: Accepts 10–15 digits with optional leading `+` (normalizes spaces/hyphens/parentheses) and enforces uniqueness across the address book.
  - **Emails**: Auto-lowercases and validates full `local@domain.tld` syntax across any valid TLD (`.com`, `.org`, `.net`, `.io`, `.edu`, `.co.in`, etc.) with case-insensitive duplicate prevention.
  - **Crash-Free Input**: Built on `fgets` + strict `strtol` parsing — immune to `scanf` infinite loops, buffer overflow bleed, and EOF hangs.
- **Atomic CSV Persistence & Compatibility**:
  - Manual **Save** menu option plus **unsaved-changes indicator (`*`)** and **Save/Ignore prompt on Exit**.
  - Atomic writes via temporary file + `rename` to prevent database corruption.
  - Loads standard 11-column CSV, count-prefixed 11-column CSV, and legacy 3-column (`name,phone,email`) CSV files with both Unix (`LF`) and Windows (`CRLF`) line endings.

---

## Project Structure

```text
address-book/
├── .github/workflows/ci.yml   # GitHub Actions CI (gcc & clang, tests, ASan/UBSan)
├── data/contacts.csv          # Sample 12-contact dataset (multi-phone & multi-email)
├── docs/ARCHITECTURE.md       # Architecture overview & module dependency diagram
├── include/
│   ├── address_book.h         # Core data structures, lifecycle & CRUD APIs
│   ├── storage.h              # CSV load/save interface
│   ├── ui.h                   # Interactive console menu & table UI
│   ├── utils.h                # Portable string & strict integer utilities
│   └── validation.h           # Input validation & normalization
├── src/
│   ├── main.c                 # CLI options & application entry point
│   ├── address_book.c         # Dynamic storage, CRUD, search, sorting
│   ├── storage.c              # Atomic CSV persistence & legacy CSV support
│   ├── ui.c                   # Interactive menu & paginated table rendering
│   ├── utils.c                # Safe string helpers
│   └── validation.c           # Name, phone, and email validators
├── tests/
│   ├── test_unit.c            # C unit test suite
│   └── test_cli.sh            # End-to-end interactive CLI integration tests
├── CONTRIBUTING.md
├── LICENSE
├── Makefile
└── README.md
```

---

## Quick Start

### Prerequisites

- `gcc` or `clang` with C11 support
- `make`
- `bash` (for CLI integration tests; on Windows, use WSL or Git Bash/MSYS2)

### Build & Run

```bash
# Clone the repository
git clone https://github.com/antonyjose681/address-book-c.git
cd address-book-c

# Build release binary (build/address_book)
make

# Run with the bundled sample database (data/contacts.csv)
make run

# Or specify a custom CSV file
./build/address_book --file my_contacts.csv
```

### CLI Options

```text
Usage: ./build/address_book [OPTIONS]

Options:
  -f, --file <path>   Path to CSV database file (default: data/contacts.csv)
  -h, --help          Show this help message and exit
  -v, --version       Show version information and exit
```

### Run Tests & Memory Sanitizers

```bash
# Run both C unit tests and CLI integration tests
make test

# Run with AddressSanitizer + UndefinedBehaviorSanitizer
make asan

# Build debug binary with symbols
make debug

# Remove build artifacts
make clean
```

---

## Sample Session

```text
Loaded 12 contacts from 'data/contacts.csv'.

####### Address Book #######
####### Features:

0. Exit
1. Add Contact
2. Search Contact
3. Edit Contact
4. Delete Contact
5. List Contacts
6. Save
7. Sort Contacts

Please select an option: 5

####### Address Book #######
####### Contact List:

========================================================================================
: S.No  : Name                     : Phone No           : Email ID                     :
========================================================================================
: 1     : Aarav Sharma             : +919876543210      : aarav.sharma@example.com     :
:       :                          : 08041289576        : aarav.work@company.co.in     :
----------------------------------------------------------------------------------------
: 2     : Alice Smith              : 0987654321         : alice.smith@example.com      :
...
========================================================================================
Showing page 1 of 3 (12 contacts)
Press: [n] Next | [p] Prev | [q] Back:
```

---

## CSV Database Format

Contacts are stored in a 11-column CSV format:

```csv
name,phone1,phone2,phone3,phone4,phone5,email1,email2,email3,email4,email5
Aarav Sharma,+919876543210,08041289576,,,,aarav.sharma@example.com,aarav.work@company.co.in,,,
```

You can also open existing 3-column `name,phone,email` CSV files directly using `--file <path>`; they will load automatically and upgrade cleanly when saved.

---

## License

This project is licensed under the [MIT License](LICENSE).
