#include <stddef.h>

/* Table-driven strict validator. The lead byte fixes the sequence length and
   a tighter range for the *second* byte; that one range is what rules out
   overlongs (E0, F0), surrogates (ED) and > U+10FFFF (F4). Every later byte
   is a plain 80..BF continuation. */
ptrdiff_t utf8_count(const unsigned char *s, size_t n, size_t *err_off)
{
    size_t i = 0;
    ptrdiff_t count = 0;

    while (i < n) {
        unsigned char b = s[i];
        size_t len, k;
        unsigned char lo = 0x80, hi = 0xBF;

        if (b < 0x80)       len = 1;
        else if (b < 0xC2)  goto bad;           /* continuation, C0, C1 */
        else if (b < 0xE0)  len = 2;
        else if (b < 0xF0) {
            len = 3;
            if (b == 0xE0) lo = 0xA0;           /* no overlong 3-byte */
            if (b == 0xED) hi = 0x9F;           /* no surrogates */
        } else if (b < 0xF5) {
            len = 4;
            if (b == 0xF0) lo = 0x90;           /* no overlong 4-byte */
            if (b == 0xF4) hi = 0x8F;           /* nothing above U+10FFFF */
        } else goto bad;

        if (len > n - i)
            goto bad;                           /* truncated by end of input */
        for (k = 1; k < len; k++) {
            unsigned char c = s[i + k];
            if (c < lo || c > hi)
                goto bad;
            lo = 0x80; hi = 0xBF;               /* only byte 2 is special */
        }
        i += len;
        count++;
    }
    return count;
bad:
    if (err_off)
        *err_off = i;
    return -1;
}
