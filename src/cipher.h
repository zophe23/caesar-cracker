/*
 * cipher.h - Caesar cipher and frequency-analysis cracker
 * Author: Marie Ophélie Collet
 *
 * Part of caesar-cracker, a small C command-line tool.
 */

#ifndef CIPHER_H
#define CIPHER_H

#include <stddef.h>

#define ALPHABET_SIZE 26

/*
 * Shift every letter in `text` by `shift` positions, in place.
 * Upper and lower case keep their case; anything that isn't A-Z or a-z
 * (digits, spaces, punctuation, accents) is left alone.
 * Negative shifts and shifts larger than 26 both work.
 */
void caesar_shift(char *text, int shift);

/*
 * Score how "English-like" a text would look if we decrypted it with
 * `shift`. Lower is better. Uses the chi-squared statistic against
 * typical English letter frequencies. Returns a huge number if the
 * text contains no letters at all.
 */
double english_score(const char *text, int shift);

/*
 * Try all 26 shifts and return the one that most likely decrypts `text`.
 * If `scores` is not NULL, it must hold 26 doubles and gets filled with
 * the score of every shift (handy for showing the ranking).
 */
int crack_shift(const char *text, double scores[ALPHABET_SIZE]);

#endif /* CIPHER_H */
