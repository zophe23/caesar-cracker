/*
 * main.c - command-line front end for caesar-cracker
 * Author: Marie Ophélie Collet
 *
 * Usage:
 *   caesar encrypt -s <shift> [-i input] [-o output]
 *   caesar decrypt -s <shift> [-i input] [-o output]
 *   caesar crack              [-i input] [-o output] [-v]
 *
 * Without -i the text is read from stdin, without -o it goes to stdout,
 * so the tool works nicely with pipes:
 *   echo "Hello" | ./caesar encrypt -s 3 | ./caesar crack
 */

#include "cipher.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Print the help text. Goes to stderr when it's shown because of an error. */
static void print_usage(FILE *out, const char *prog)
{
    fprintf(out,
            "Usage:\n"
            "  %s encrypt -s <shift> [-i input] [-o output]\n"
            "  %s decrypt -s <shift> [-i input] [-o output]\n"
            "  %s crack              [-i input] [-o output] [-v]\n"
            "\n"
            "Options:\n"
            "  -s <n>     shift to use (any whole number, negatives are fine)\n"
            "  -i <file>  read from a file instead of standard input\n"
            "  -o <file>  write to a file instead of standard output\n"
            "  -v         crack mode only: show how every shift scored\n"
            "  -h         show this help\n",
            prog, prog, prog);
}

/*
 * Read an entire stream into one heap-allocated, '\0'-terminated string.
 * We don't know the size in advance (stdin could be anything), so the
 * buffer starts small and doubles whenever it fills up.
 * The caller has to free() the result. Returns NULL if memory runs out.
 */
static char *read_all(FILE *in)
{
    size_t capacity = 1024;
    size_t length = 0;
    char *buffer = malloc(capacity);

    if (buffer == NULL)
        return NULL;

    size_t n;
    while ((n = fread(buffer + length, 1, capacity - length - 1, in)) > 0) {
        length += n;

        if (length + 1 == capacity) {
            capacity *= 2;
            char *bigger = realloc(buffer, capacity);
            if (bigger == NULL) {
                free(buffer);
                return NULL;
            }
            buffer = bigger;
        }
    }

    buffer[length] = '\0';
    return buffer;
}

/*
 * Turn a string like "-3" or "13" into an int.
 * Returns 0 on success, -1 if it isn't a clean whole number.
 */
static int parse_int(const char *str, int *result)
{
    char *end;
    long value = strtol(str, &end, 10);

    if (*str == '\0' || *end != '\0')
        return -1;

    *result = (int)value;
    return 0;
}

int main(int argc, char *argv[])
{
    const char *prog = argv[0];

    if (argc < 2) {
        print_usage(stderr, prog);
        return 1;
    }

    const char *mode = argv[1];

    if (strcmp(mode, "-h") == 0 || strcmp(mode, "--help") == 0) {
        print_usage(stdout, prog);
        return 0;
    }

    int is_encrypt = strcmp(mode, "encrypt") == 0;
    int is_decrypt = strcmp(mode, "decrypt") == 0;
    int is_crack = strcmp(mode, "crack") == 0;

    if (!is_encrypt && !is_decrypt && !is_crack) {
        fprintf(stderr, "Error: unknown mode '%s'\n\n", mode);
        print_usage(stderr, prog);
        return 1;
    }

    /* ---- Read the options that come after the mode ---- */
    int shift = 0;
    int have_shift = 0;
    int verbose = 0;
    const char *in_path = NULL;
    const char *out_path = NULL;

    for (int i = 2; i < argc; i++) {
        const char *arg = argv[i];

        /* -s, -i and -o each need a value right after them. */
        if ((strcmp(arg, "-s") == 0 || strcmp(arg, "-i") == 0 ||
             strcmp(arg, "-o") == 0) && i + 1 >= argc) {
            fprintf(stderr, "Error: %s needs a value\n", arg);
            return 1;
        }

        if (strcmp(arg, "-s") == 0) {
            if (parse_int(argv[++i], &shift) != 0) {
                fprintf(stderr, "Error: '%s' is not a valid shift\n", argv[i]);
                return 1;
            }
            have_shift = 1;
        } else if (strcmp(arg, "-i") == 0) {
            in_path = argv[++i];
        } else if (strcmp(arg, "-o") == 0) {
            out_path = argv[++i];
        } else if (strcmp(arg, "-v") == 0) {
            verbose = 1;
        } else if (strcmp(arg, "-h") == 0) {
            print_usage(stdout, prog);
            return 0;
        } else {
            fprintf(stderr, "Error: unknown option '%s'\n", arg);
            return 1;
        }
    }

    if ((is_encrypt || is_decrypt) && !have_shift) {
        fprintf(stderr, "Error: %s needs a shift, e.g. -s 3\n", mode);
        return 1;
    }

    /* ---- Read the input ---- */
    FILE *in = stdin;
    if (in_path != NULL) {
        in = fopen(in_path, "rb");
        if (in == NULL) {
            perror(in_path); /* prints e.g. "notes.txt: No such file or directory" */
            return 1;
        }
    }

    char *text = read_all(in);
    if (in != stdin)
        fclose(in);

    if (text == NULL) {
        fprintf(stderr, "Error: out of memory while reading input\n");
        return 1;
    }

    /* ---- Do the actual work ---- */
    if (is_encrypt) {
        caesar_shift(text, shift);
    } else if (is_decrypt) {
        caesar_shift(text, -shift); /* decrypting = shifting backwards */
    } else {
        double scores[ALPHABET_SIZE];
        int best = crack_shift(text, scores);

        /*
         * The guessed key goes to stderr so stdout only contains the
         * decrypted text. That way `crack > out.txt` gives a clean file.
         */
        fprintf(stderr, "Best guess: shift %d\n", best);

        if (verbose) {
            /* Sort shift numbers by score (simple selection sort, only 26 items). */
            int order[ALPHABET_SIZE];
            for (int i = 0; i < ALPHABET_SIZE; i++)
                order[i] = i;

            for (int i = 0; i < ALPHABET_SIZE - 1; i++) {
                int min = i;
                for (int j = i + 1; j < ALPHABET_SIZE; j++)
                    if (scores[order[j]] < scores[order[min]])
                        min = j;
                int tmp = order[i];
                order[i] = order[min];
                order[min] = tmp;
            }

            fprintf(stderr, "\nRank  Shift  Score (lower = more English-like)\n");
            for (int i = 0; i < 5; i++)
                fprintf(stderr, "%4d  %5d  %10.2f\n", i + 1, order[i], scores[order[i]]);
            fprintf(stderr, "\n");
        }

        caesar_shift(text, -best);
    }

    /* ---- Write the result ---- */
    FILE *out = stdout;
    if (out_path != NULL) {
        out = fopen(out_path, "wb");
        if (out == NULL) {
            perror(out_path);
            free(text);
            return 1;
        }
    }

    fputs(text, out);

    if (out != stdout)
        fclose(out);

    free(text);
    return 0;
}
