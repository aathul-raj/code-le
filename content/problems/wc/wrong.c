/* Bug: counts an unterminated final line as a line, the way people count
   "lines of text" rather than newlines. */
#include <ctype.h>
#include <stdio.h>

int main(void)
{
    long lines = 0, words = 0, bytes = 0;
    int c, prev = '\n', in_word = 0;

    while ((c = getchar()) != EOF) {
        bytes++;
        if (c == '\n')
            lines++;
        if (isspace(c)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            words++;
        }
        prev = c;
    }
    if (prev != '\n')
        lines++;
    printf("%ld %ld %ld\n", lines, words, bytes);
    return 0;
}
