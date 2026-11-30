/* Plausible bug: the textbook "subtract if smaller precedes larger" parser
   with a repeat limit. It rejects IIII but accepts IC, VX and IXI. */
#include <stddef.h>
#include <string.h>

int to_roman(int n, char *buf, size_t cap)
{
    static const int val[] = { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
    static const char *const sym[] = { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };
    char tmp[32];
    size_t len = 0;
    int i;
    if (n < 1 || n > 3999) return -1;
    tmp[0] = '\0';
    for (i = 0; i < 13; i++)
        while (n >= val[i]) { strcat(tmp, sym[i]); n -= val[i]; }
    len = strlen(tmp);
    if (len + 1 > cap) return -1;
    memcpy(buf, tmp, len + 1);
    return (int)len;
}

static int v(char c)
{
    switch (c) {
    case 'I': return 1; case 'V': return 5; case 'X': return 10; case 'L': return 50;
    case 'C': return 100; case 'D': return 500; case 'M': return 1000;
    }
    return 0;
}

int from_roman(const char *s)
{
    int total = 0, run = 0, i;
    char prev = 0;
    if (!*s) return -1;
    for (i = 0; s[i]; i++) {
        int a = v(s[i]), b = v(s[i + 1]);
        if (!a) return -1;
        run = s[i] == prev ? run + 1 : 1;
        if (run > 3) return -1;
        prev = s[i];
        total += a < b ? -a : a;
    }
    return total > 0 && total < 4000 ? total : -1;
}
