#include <stddef.h>
#include <stdint.h>

char *itoa_base(int64_t value, int base, char *buf, size_t cap)
{
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    char tmp[65];
    size_t n = 0, need, i = 0;
    /* Negate in unsigned space: -INT64_MIN overflows int64_t, but 0u - x is well defined. */
    uint64_t mag = value < 0 ? (uint64_t)0 - (uint64_t)value : (uint64_t)value;

    if (base < 2 || base > 36)
        return NULL;
    do {
        tmp[n++] = digits[mag % (unsigned)base];
        mag /= (unsigned)base;
    } while (mag);

    need = n + (value < 0) + 1;
    if (need > cap)
        return NULL;
    if (value < 0)
        buf[i++] = '-';
    while (n)
        buf[i++] = tmp[--n];
    buf[i] = '\0';
    return buf;
}
