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
    uint64_t acc = 0, limit, cutoff;
    unsigned cutlim;

    if (overflow) *overflow = 0;
    if (endptr) *endptr = (char *)s;
    if (base != 0 && (base < 2 || base > 36))
        return 0;

    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        p++;
    if (*p == '+' || *p == '-')
        neg = *p++ == '-';

    /* Take "0x" only if a hex digit follows; otherwise the 0 is the number. */
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && digit(p[2]) < 16) {
        p += 2;
        base = 16;
    } else if (base == 0) {
        base = p[0] == '0' ? 8 : 10;
    }

    /* Work with the magnitude in unsigned: |INT64_MIN| = INT64_MAX + 1 fits. */
    limit = neg ? (uint64_t)INT64_MAX + 1 : (uint64_t)INT64_MAX;
    cutoff = limit / (unsigned)base;
    cutlim = (unsigned)(limit % (unsigned)base);

    for (;; p++) {
        int d = digit(*p);
        if (d >= base)
            break;
        any = 1;
        if (ovf)
            continue;                   /* keep consuming digits */
        if (acc > cutoff || (acc == cutoff && (unsigned)d > cutlim))
            ovf = 1;                    /* acc * base + d would exceed limit */
        else
            acc = acc * (unsigned)base + (unsigned)d;
    }

    if (!any)
        return 0;                       /* endptr already = s */
    if (endptr) *endptr = (char *)p;
    if (ovf) {
        if (overflow) *overflow = 1;
        return neg ? INT64_MIN : INT64_MAX;
    }
    /* Negate in unsigned space; converting 2^63 back is exact for INT64_MIN. */
    return neg ? (int64_t)(0 - acc) : (int64_t)acc;
}
