#include <stdio.h>
#include <string.h>

static void line(unsigned long off, const unsigned char *b, size_t n)
{
    size_t i;
    printf("%08lx ", off);
    for (i = 0; i < 16; i++) {
        if (i == 8) putchar(' ');
        if (i < n) printf(" %02x", b[i]);
        else fputs("   ", stdout);
    }
    fputs("  |", stdout);
    for (i = 0; i < n; i++)
        putchar(b[i] >= 0x20 && b[i] <= 0x7e ? b[i] : '.');
    puts("|");
}

int main(void)
{
    unsigned char cur[16], prev[16];
    unsigned long off = 0;
    size_t n;
    int have_prev = 0, squeezing = 0;

    while ((n = fread(cur, 1, sizeof cur, stdin)) > 0) {
        if (n == 16 && have_prev && memcmp(cur, prev, 16) == 0) {
            if (!squeezing) puts("*");
            squeezing = 1;
        } else {
            line(off, cur, n);
            squeezing = 0;
        }
        memcpy(prev, cur, n);
        have_prev = n == 16;
        off += n;
        if (n < 16) break;
    }
    if (off) printf("%08lx\n", off);
    return 0;
}
