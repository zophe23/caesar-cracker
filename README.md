# caesar-cracker

A small command-line tool in C that encrypts and decrypts text with the Caesar cipher, and can also **crack it on its own** without knowing the key.

It started as a lab exercise in my first semester of Information Engineering at HAW Hamburg. The lab only asked for a function that shifts letters. I wanted to see if I could also break the cipher automatically, so I added that part, along with file support and some tests.

```
$ ./caesar crack -i examples/secret.txt
Best guess: shift 7
Julius Caesar used this cipher to send military messages more than two
thousand years ago. ...
```

## How the cracking works

There are only 26 possible keys, so the program tries all of them. The hard part is telling which result is the "real" text.

To do that it uses letter frequencies. In normal English, `e` makes up about 12.7% of all letters, `t` about 9%, and `z` almost never shows up. For each of the 26 shifts, the program counts the letters and compares them to those numbers using a [chi-squared test](https://en.wikipedia.org/wiki/Chi-squared_test). The shift whose letter counts look most like English wins.

Run it with `-v` to see how close the race was:

```
$ ./caesar crack -v -i examples/secret.txt
Best guess: shift 7

Rank  Shift  Score (lower = more English-like)
   1      7       27.91
   2     13      654.09
   3     23      982.66
```

It works best on a sentence or two of English. With only a few words there's not enough data, so it can guess wrong.

## Build

You need a C compiler (gcc or clang) and `make`.

```sh
make          # builds ./caesar
make test     # runs the test suite
```

Without `make`:

```sh
gcc -std=c99 -Wall -Wextra -o caesar src/main.c src/cipher.c
```

## Usage

```sh
./caesar encrypt -s <shift> [-i input] [-o output]
./caesar decrypt -s <shift> [-i input] [-o output]
./caesar crack              [-i input] [-o output] [-v]
```

| Option      | Meaning                                              |
|-------------|------------------------------------------------------|
| `-s <n>`    | Shift to use. Negative numbers and numbers above 26 are fine. |
| `-i <file>` | Read from a file instead of the keyboard / a pipe     |
| `-o <file>` | Write to a file instead of the screen                |
| `-v`        | Crack mode only: show the top 5 candidate shifts     |

If you leave out `-i` and `-o`, it reads from standard input and writes to standard output, so you can chain it with pipes:

```sh
echo "Hello, World!" | ./caesar encrypt -s 3
# Khoor, Zruog!

echo "Hello, World!" | ./caesar encrypt -s 3 | ./caesar decrypt -s 3
# Hello, World!

./caesar encrypt -s 11 -i notes.txt -o notes.secret
./caesar crack -i notes.secret
```

Only the letters A-Z and a-z get shifted. Upper and lower case stay as they are, and numbers, spaces and punctuation pass through untouched.

## Project layout

```
src/
  cipher.h      the public functions
  cipher.c      shifting and the frequency-analysis cracker
  main.c        argument parsing and file input/output
tests/
  run_tests.sh  end-to-end tests (make test)
examples/
  secret.txt    an encrypted paragraph to try the cracker on
```

## What I learned

- Why `%` in C behaves differently with negative numbers (`-3 % 26` is `-3`, not `23`), which was a real bug in my first version.
- Reading input of unknown length with a buffer that grows using `realloc`.
- Splitting a program into a header, a library file and a `main`.
- Keeping messages on `stderr` and data on `stdout`, so the tool works well with pipes.
- A little statistics: using the chi-squared test to measure how "English" a text looks.

## Author

Marie Ophélie Collet, Information Engineering student at HAW Hamburg
