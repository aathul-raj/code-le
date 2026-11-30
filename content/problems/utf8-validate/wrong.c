/* Plausible bug: checks lengths and continuation bytes, but not the
   shortest-form, surrogate and U+10FFFF rules. */
#include <stddef.h>

ptrdiff_t utf8_count(const unsigned char *s, size_t n, size_t *err_off)
{
    size_t i = 0, len, k;
    ptrdiff_t count = 0;

    while (i < n) {
        unsigned char b = s[i];
        if (b < 0x80) len = 1;
        else if ((b & 0xE0) == 0xC0) len = 2;
        else if ((b & 0xF0) == 0xE0) len = 3;
        else if ((b & 0xF8) == 0xF0) len = 4;
        else goto bad;
        if (len > n - i) goto bad;
        for (k = 1; k < len; k++)
            if ((s[i + k] & 0xC0) != 0x80) goto bad;
        i += len;
        count++;
    }
    return count;
bad:
    if (err_off) *err_off = i;
    return -1;
}
