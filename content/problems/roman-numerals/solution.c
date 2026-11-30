#include <stddef.h>
#include <string.h>

static const char *const DIG[4][10] = {
    { "", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX" },
    { "", "X", "XX", "XXX", "XL", "L", "LX", "LXX", "LXXX", "XC" },
    { "", "C", "CC", "CCC", "CD", "D", "DC", "DCC", "DCCC", "CM" },
    { "", "M", "MM", "MMM", "", "", "", "", "", "" },
};

int to_roman(int n, char *buf, size_t cap)
{
    char tmp[16];
    size_t len = 0, i;
    int place, div = 1000;

    if (n < 1 || n > 3999)
        return -1;
    for (place = 3; place >= 0; place--, div /= 10) {
        const char *d = DIG[place][n / div % 10];
        for (i = 0; d[i]; i++)
            tmp[len++] = d[i];
    }
    if (len + 1 > cap)
        return -1;
    memcpy(buf, tmp, len);
    buf[len] = '\0';
    return (int)len;
}

/* Canonical parsing: at each place, from thousands down, take the longest
   table entry that is a prefix of the rest. Because each place's entries
   use only that place's letters, a greedy longest match is unambiguous.
   Whatever is left over at the end means the input wasn't canonical. */
int from_roman(const char *s)
{
    int place, value = 0, mul = 1000;

    for (place = 3; place >= 0; place--, mul /= 10) {
        int best = 0, d;
        size_t best_len = 0;
        for (d = 1; d <= 9; d++) {
            size_t l = strlen(DIG[place][d]);
            if (l > best_len && strncmp(s, DIG[place][d], l) == 0) {
                best = d;
                best_len = l;
            }
        }
        value += best * mul;
        s += best_len;
    }
    return *s == '\0' && value > 0 ? value : -1;
}
