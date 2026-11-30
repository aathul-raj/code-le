/* Plausible bug: a lenient decoder. It strips trailing '=' and decodes what
   is left, so it never checks the padding bits, and a signed char indexes
   the table so bytes >= 0x80 are handled only by luck. */
#include <stddef.h>
#include <stdint.h>

static const char ALPHA[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t b64_encode(const unsigned char *src, size_t n, char *dst)
{
    size_t i, o = 0;
    for (i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)src[i] << 16;
        if (i + 1 < n) v |= (uint32_t)src[i + 1] << 8;
        if (i + 2 < n) v |= src[i + 2];
        dst[o++] = ALPHA[v >> 18];
        dst[o++] = ALPHA[v >> 12 & 63];
        dst[o++] = i + 1 < n ? ALPHA[v >> 6 & 63] : '=';
        dst[o++] = i + 2 < n ? ALPHA[v & 63] : '=';
    }
    dst[o] = '\0';
    return o;
}

static int val(int c)
{
    const char *p;
    for (p = ALPHA; *p; p++) if (*p == c) return (int)(p - ALPHA);
    return -1;
}

ptrdiff_t b64_decode(const char *src, size_t len, unsigned char *dst)
{
    size_t i, o = 0, k = 0;
    uint32_t acc = 0;
    if (len % 4) return -1;
    while (len > 0 && src[len - 1] == '=') len--;
    for (i = 0; i < len; i++) {
        int v = val(src[i]);
        if (v < 0) return -1;
        acc = acc << 6 | (uint32_t)v;
        if (++k == 4) {
            dst[o++] = (unsigned char)(acc >> 16);
            dst[o++] = (unsigned char)(acc >> 8);
            dst[o++] = (unsigned char)acc;
            acc = 0; k = 0;
        }
    }
    if (k == 1) return -1;
    if (k == 2) dst[o++] = (unsigned char)(acc >> 4);
    if (k == 3) { dst[o++] = (unsigned char)(acc >> 10); dst[o++] = (unsigned char)(acc >> 2); }
    return (ptrdiff_t)o;
}
