#include <ctype.h>
#include <stdio.h>

int main(void)
{
    long long lines = 0, words = 0, bytes = 0;
    int c, in_word = 0;

    /* getchar returns 0..255 or EOF, so isspace(c) is always defined. */
    while ((c = getchar()) != EOF) {
        bytes++;
        if (c == '\n')
            lines++;
        if (isspace(c)) {
            in_word = 0;
        } else if (!in_word) {
            /* a word is counted at its first byte */
            in_word = 1;
            words++;
        }
    }
    printf("%lld %lld %lld\n", lines, words, bytes);
    return 0;
}
