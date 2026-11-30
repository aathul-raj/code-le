#include <stddef.h>

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Read pointer r, write pointer w <= r: the output is never longer than
   what has been read, so decoding in place is safe. */
ptrdiff_t url_decode(char *s, int plus_is_space)
{
    const char *r = s;
    char *w = s;

    while (*r) {
        if (*r == '%') {
            /* hexval('\0') is -1, so this never reads past the NUL */
            int hi = hexval(r[1]), lo = hi < 0 ? -1 : hexval(r[2]);
            if (lo < 0)
                return -1;
            *w++ = (char)(hi << 4 | lo);
            r += 3;
        } else if (*r == '+' && plus_is_space) {
            *w++ = ' ';
            r++;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
    return w - s;
}
