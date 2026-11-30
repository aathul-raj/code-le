/* Classic bug: negate the signed value first. -INT64_MIN is still negative,
   so the digit loop never runs and INT64_MIN formats as "-". */
#include <stddef.h>
#include <stdint.h>

char *itoa_base(int64_t value, int base, char *buf, size_t cap)
{
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    char tmp[66];
    size_t n = 0, i = 0;
    int neg = value < 0;

    if (base < 2 || base > 36)
        return NULL;
    if (neg)
        value = -value;
    if (value == 0)
        tmp[n++] = '0';
    while (value > 0) {
        tmp[n++] = digits[value % base];
        value /= base;
    }
    if (n + neg + 1 > cap)
        return NULL;
    if (neg)
        buf[i++] = '-';
    while (n)
        buf[i++] = tmp[--n];
    buf[i] = '\0';
    return buf;
}
