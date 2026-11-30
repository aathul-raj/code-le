/* Bug: prints '*' for every repeated line instead of once per run. */
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char cur[16], prev[16];
    unsigned long off = 0;
    size_t n, i;
    int have_prev = 0;

    while ((n = fread(cur, 1, sizeof cur, stdin)) > 0) {
        if (n == 16 && have_prev && memcmp(cur, prev, 16) == 0) {
            puts("*");
        } else {
            printf("%08lx ", off);
            for (i = 0; i < 16; i++) {
                if (i == 8) putchar(' ');
                if (i < n) printf(" %02x", cur[i]); else fputs("   ", stdout);
            }
            fputs("  |", stdout);
            for (i = 0; i < n; i++) putchar(cur[i] >= 0x20 && cur[i] <= 0x7e ? cur[i] : '.');
            puts("|");
        }
        memcpy(prev, cur, n);
        have_prev = n == 16;
        off += n;
    }
    if (off) printf("%08lx\n", off);
    return 0;
}
