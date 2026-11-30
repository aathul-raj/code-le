/* Plausible bug: accumulates the positive magnitude in int64_t and negates
   at the end, so "-9223372036854775808" (whose magnitude doesn't fit in
   int64_t) is reported as an overflow. */
#include <stddef.h>
#include <stdint.h>

static int digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return 99;
}

int64_t strtoi64(const char *s, char **endptr, int base, int *overflow)
{
    const char *p = s;
    int neg = 0, any = 0, ovf = 0;
    int64_t acc = 0;

    if (overflow) *overflow = 0;
    if (endptr) *endptr = (char *)s;
    if (base != 0 && (base < 2 || base > 36)) return 0;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    if (*p == '+' || *p == '-') neg = *p++ == '-';
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && digit(p[2]) < 16) {
        p += 2; base = 16;
    } else if (base == 0) base = p[0] == '0' ? 8 : 10;

    for (;; p++) {
        int d = digit(*p);
        if (d >= base) break;
        any = 1;
        if (ovf) continue;
        if (acc > (INT64_MAX - d) / base) ovf = 1;
        else acc = acc * base + d;
    }
    if (!any) return 0;
    if (endptr) *endptr = (char *)p;
    if (ovf) { if (overflow) *overflow = 1; return neg ? INT64_MIN : INT64_MAX; }
    return neg ? -acc : acc;
}
