#!/bin/sh
# Small end-to-end tests for the caesar tool.
# Run with:  make test

BIN=./caesar
pass=0
fail=0

check() {
    # $1 = test name, $2 = expected, $3 = actual
    if [ "$2" = "$3" ]; then
        echo "  ok    $1"
        pass=$((pass + 1))
    else
        echo "  FAIL  $1"
        echo "        expected: $2"
        echo "        got:      $3"
        fail=$((fail + 1))
    fi
}

echo "Running tests..."

# Basic shifting, including wrap-around from Z back to A
check "encrypt shift 3" "Khoor, Zruog! 123" "$(printf 'Hello, World! 123' | $BIN encrypt -s 3)"
check "wrap around"     "ABC abc"           "$(printf 'XYZ xyz' | $BIN encrypt -s 3)"

# Negative and oversized shifts (the original lab code broke on negatives)
check "negative shift"  "Ebiil"             "$(printf 'Hello' | $BIN encrypt -s -3)"
check "shift of 29"     "Khoor"             "$(printf 'Hello' | $BIN encrypt -s 29)"

# Decrypting undoes encrypting
msg="The quick brown fox jumps over the lazy dog."
check "round trip"      "$msg"              "$(printf '%s' "$msg" | $BIN encrypt -s 11 | $BIN decrypt -s 11)"

# The cracker finds the key without being told
plain="Meet me at the old library after the lecture, and bring the notes from last week."
for s in 1 7 13 19 25; do
    got=$(printf '%s' "$plain" | $BIN encrypt -s $s | $BIN crack 2>/dev/null)
    check "crack shift $s" "$plain" "$got"
done

# Reading from and writing to files
tmp_in=$(mktemp)
tmp_out=$(mktemp)
printf 'File test' > "$tmp_in"
$BIN encrypt -s 5 -i "$tmp_in" -o "$tmp_out"
check "file in/out"     "Knqj yjxy"         "$(cat "$tmp_out")"
rm -f "$tmp_in" "$tmp_out"

# Bad input should fail with a non-zero exit code
$BIN encrypt 2>/dev/null </dev/null;           check "missing shift fails" "1" "$?"
$BIN encrypt -s abc 2>/dev/null </dev/null;    check "bad shift fails"     "1" "$?"
$BIN crack -i does_not_exist.txt 2>/dev/null;  check "missing file fails"  "1" "$?"

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
