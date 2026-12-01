/*
 * cipher.c - Caesar cipher and frequency-analysis cracker
 * Author: Marie Ophélie Collet
 *
 * The shifting part started life as a uni lab exercise (Software
 * Construction 1, HAW Hamburg). The cracker is the fun addition: it
 * guesses the key without being told, just by looking at which letters
 * show up most often.
 */

#include "cipher.h"

#include <float.h>

/*
 * How often each letter appears in normal English text, in percent.
 * 'e' is by far the most common, 'z' the rarest. These numbers come
 * from large text samples and are what the cracker compares against.
 */
static const double ENGLISH_FREQ[ALPHABET_SIZE] = {
    8.167, 1.492, 2.782, 4.253, 12.702, 2.228, 2.015, /* a - g */
    6.094, 6.966, 0.153, 0.772, 4.025,  2.406, 6.749, /* h - n */
    7.507, 1.929, 0.095, 5.987, 6.327,  9.056, 2.758, /* o - u */
    0.978, 2.360, 0.150, 1.974, 0.074                 /* v - z */
};

/*
 * Bring any shift into the range 0..25.
 * In C, -3 % 26 is -3 (not 23), so the original lab version broke on
 * negative shifts. Adding 26 after the first % fixes that.
 */
static int normalize_shift(int shift)
{
    return ((shift % ALPHABET_SIZE) + ALPHABET_SIZE) % ALPHABET_SIZE;
}

void caesar_shift(char *text, int shift)
{
    int s = normalize_shift(shift);

    for (size_t i = 0; text[i] != '\0'; i++) {
        char c = text[i];

        if (c >= 'A' && c <= 'Z') {
            /* Map A-Z to 0-25, shift, wrap around with %, map back. */
            text[i] = (char)('A' + (c - 'A' + s) % ALPHABET_SIZE);
        } else if (c >= 'a' && c <= 'z') {
            text[i] = (char)('a' + (c - 'a' + s) % ALPHABET_SIZE);
        }
        /* Everything else stays exactly as it was. */
    }
}

double english_score(const char *text, int shift)
{
    int counts[ALPHABET_SIZE] = {0};
    int total = 0;
    int s = normalize_shift(shift);

    /*
     * Count letters as they would look after decrypting with `shift`.
     * Decrypting means shifting backwards, so we subtract s.
     * We don't touch the text itself, we only count.
     */
    for (size_t i = 0; text[i] != '\0'; i++) {
        char c = text[i];
        int index;

        if (c >= 'A' && c <= 'Z')
            index = c - 'A';
        else if (c >= 'a' && c <= 'z')
            index = c - 'a';
        else
            continue;

        index = (index - s + ALPHABET_SIZE) % ALPHABET_SIZE;
        counts[index]++;
        total++;
    }

    if (total == 0)
        return DBL_MAX; /* no letters, nothing to judge */

    /*
     * Chi-squared: for each letter, compare how often we saw it with
     * how often we'd expect it in English. Big differences get squared,
     * so a text that looks nothing like English ends up with a big score.
     */
    double chi = 0.0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        double expected = total * ENGLISH_FREQ[i] / 100.0;
        double diff = counts[i] - expected;
        chi += diff * diff / expected;
    }
    return chi;
}

int crack_shift(const char *text, double scores[ALPHABET_SIZE])
{
    int best = 0;
    double best_score = DBL_MAX;

    /* Only 26 possible keys, so we can simply try every single one. */
    for (int s = 0; s < ALPHABET_SIZE; s++) {
        double score = english_score(text, s);

        if (scores != NULL)
            scores[s] = score;

        if (score < best_score) {
            best_score = score;
            best = s;
        }
    }
    return best;
}
