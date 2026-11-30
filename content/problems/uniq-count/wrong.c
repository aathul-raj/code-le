/* Bug: a fixed fgets buffer. Lines longer than the buffer are split into
   chunks that are counted as separate lines. */
#include <stdio.h>
#include <string.h>

static char prev[4096], cur[4096];

int main(void)
{
    int count = 0;

    while (fgets(cur, sizeof cur, stdin)) {
        cur[strcspn(cur, "\n")] = '\0';
        if (count && strcmp(cur, prev) == 0) {
            count++;
            continue;
        }
        if (count)
            printf("%7d %s\n", count, prev);
        count = 1;
        strcpy(prev, cur);
    }
    if (count)
        printf("%7d %s\n", count, prev);
    return 0;
}
