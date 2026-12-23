# Contributing to Address Book

Thank you for your interest in contributing!

## Development Workflow

1. Fork the repository and create a feature branch:
   ```bash
   git checkout -b feat/your-feature-name
   ```
2. Build and verify all tests pass locally:
   ```bash
   make clean
   make test
   make asan
   ```
3. Commit with clear, concise messages and open a Pull Request.

## Coding Standards

- Follow **ISO C11** (`-std=c11`).
- Code must compile cleanly with zero warnings under `-Wall -Wextra -Werror -Wpedantic -Wshadow -Wformat=2`.
- All changes must pass both the C unit test suite (`make test-unit`) and CLI integration tests (`make test-cli`), with zero memory leaks or undefined behavior under ASan/UBSan (`make asan`).
- Keep UI logic (`src/ui.c`), domain logic (`src/address_book.c`), validation (`src/validation.c`), and persistence (`src/storage.c`) cleanly separated.
