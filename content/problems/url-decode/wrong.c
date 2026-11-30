/* Plausible bug: decodes %XX first, then converts '+' to space in a second
   pass, so an encoded %2B also turns into a space. */
#include <stddef.h>

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

ptrdiff_t url_decode(char *s, int plus_is_space)
{
    const char *r = s;
    char *w = s, *p;
    while (*r) {
        if (*r == '%') {
            int hi = hexval(r[1]), lo = hi < 0 ? -1 : hexval(r[2]);
            if (lo < 0) return -1;
            *w++ = (char)(hi << 4 | lo);
            r += 3;
        } else *w++ = *r++;
    }
    *w = '\0';
    if (plus_is_space)
        for (p = s; p < w; p++) if (*p == '+') *p = ' ';
    return w - s;
}
