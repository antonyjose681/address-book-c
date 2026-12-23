#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/address_book}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "Running CLI integration tests against $BIN..."

# 1. --help and --version flags
"$BIN" --help | grep -q "Usage:"
"$BIN" --version | grep -q "address-book 1.0.0"

# Unknown flag returns non-zero
if "$BIN" --unknown-flag >/dev/null 2>&1; then
    echo "FAIL: expected non-zero exit for unknown flag"
    exit 1
fi
echo "[PASS] cli_flags"

# 2. Non-numeric input recovery + Add contact with multi-phone, multi-email, validation retry, Save & Exit
DB="$TMP_DIR/contacts.csv"
OUTPUT="$("$BIN" --file "$DB" <<'EOF'
abc
1
1
Jayakumar
2
123
08041289576
2
2
08095666333
3
invalid-email
B.Jayakumar@Emertxe.ORG
3
2
jaya@company.io
0
0
Y
EOF
)"

echo "$OUTPUT" | grep -q "Invalid option!"
echo "$OUTPUT" | grep -q "Contact 'Jayakumar' added successfully (S.No 1)."
echo "$OUTPUT" | grep -q "Exiting. Data saved in"
grep -q "Jayakumar,08041289576,08095666333,,,,b.jayakumar@emertxe.org,jaya@company.io,,," "$DB"
echo "[PASS] cli_add_validate_and_save"

# 3. Search by Name, alternate Phone, alternate Email, Serial No; Edit (remove phone, rename); Delete
OUTPUT2="$("$BIN" --file "$DB" <<'EOF'
2
2
08095666333
q
4
1
q
0
3
1
jaya
s
1
2
2

1
Jayakumar B
0
6
0
EOF
)"

echo "$OUTPUT2" | grep -q "08095666333"
echo "$OUTPUT2" | grep -q "Phone Number 2 removed."
echo "$OUTPUT2" | grep -q "Name saved: Jayakumar B"
echo "$OUTPUT2" | grep -q "Done. Saved 1 contact"
grep -q "Jayakumar B,08041289576,,,,,b.jayakumar@emertxe.org,jaya@company.io,,," "$DB"
echo "[PASS] cli_search_and_edit"

# 4. Delete contact & verify empty reload
OUTPUT3="$("$BIN" --file "$DB" <<'EOF'
4
4
1
s
1
Y
0
Y
EOF
)"

echo "$OUTPUT3" | grep -q "Contact 'Jayakumar B' (S.No 1) deleted successfully."
OUTPUT4="$("$BIN" --file "$DB" <<'EOF'
5
0
EOF
)"
echo "$OUTPUT4" | grep -q "No contacts found."
echo "[PASS] cli_delete_and_persist"

# 5. Pagination and Sorting with sample dataset (12 contacts = 3 pages)
SAMPLE_COPY="$TMP_DIR/sample.csv"
cp data/contacts.csv "$SAMPLE_COPY"
OUTPUT5="$("$BIN" --file "$SAMPLE_COPY" <<'EOF'
5
n
n
p
q
7
2
5
q
0
N
EOF
)"

echo "$OUTPUT5" | grep -q "Showing page 1 of 3 (12 contacts)"
echo "$OUTPUT5" | grep -q "Showing page 2 of 3 (12 contacts)"
echo "$OUTPUT5" | grep -q "Showing page 3 of 3 (12 contacts)"
echo "$OUTPUT5" | grep -q "Contacts sorted successfully."
echo "$OUTPUT5" | grep -q "Priya Nair"
echo "$OUTPUT5" | grep -q "Exiting without saving changes."
echo "[PASS] cli_pagination_sort_and_discard"

echo "All CLI integration tests passed!"
