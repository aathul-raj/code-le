#include <stddef.h>
#include <stdint.h>

static const char ALPHA[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t b64_encode(const unsigned char *src, size_t n, char *dst)
{
    size_t i, o = 0;
    for (i = 0; i + 2 < n; i += 3) {
        uint32_t v = (uint32_t)src[i] << 16 | (uint32_t)src[i + 1] << 8 | src[i + 2];
        dst[o++] = ALPHA[v >> 18];
        dst[o++] = ALPHA[v >> 12 & 63];
        dst[o++] = ALPHA[v >> 6 & 63];
        dst[o++] = ALPHA[v & 63];
    }
    if (n - i == 1) {
        uint32_t v = (uint32_t)src[i] << 16;
        dst[o++] = ALPHA[v >> 18];
        dst[o++] = ALPHA[v >> 12 & 63];
        dst[o++] = '=';
        dst[o++] = '=';
    } else if (n - i == 2) {
        uint32_t v = (uint32_t)src[i] << 16 | (uint32_t)src[i + 1] << 8;
        dst[o++] = ALPHA[v >> 18];
        dst[o++] = ALPHA[v >> 12 & 63];
        dst[o++] = ALPHA[v >> 6 & 63];
        dst[o++] = '=';
    }
    dst[o] = '\0';
    return o;
}

/* Value of one alphabet character, or -1. Takes unsigned char so bytes
   >= 0x80 are just "not in the alphabet" instead of negative indices. */
static int val(unsigned char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

ptrdiff_t b64_decode(const char *src, size_t len, unsigned char *dst)
{
    const unsigned char *s = (const unsigned char *)src;
    size_t i, o = 0;

    if (len % 4)
        return -1;
    for (i = 0; i < len; i += 4) {
        int a = val(s[i]), b = val(s[i + 1]), c = val(s[i + 2]), d = val(s[i + 3]);
        int last = i + 4 == len;
        uint32_t v;

        if (a < 0 || b < 0)
            return -1;                      /* '=' never allowed in slots 0, 1 */
        if (last && s[i + 2] == '=' && s[i + 3] == '=') {
            if (b & 15) return -1;          /* 4 unused bits must be zero */
            dst[o++] = (unsigned char)(a << 2 | b >> 4);
            break;
        }
        if (last && s[i + 3] == '=') {
            if (c < 0 || (c & 3)) return -1; /* 2 unused bits must be zero */
            v = (uint32_t)a << 18 | (uint32_t)b << 12 | (uint32_t)c << 6;
            dst[o++] = (unsigned char)(v >> 16);
            dst[o++] = (unsigned char)(v >> 8);
            break;
        }
        if (c < 0 || d < 0)
            return -1;
        v = (uint32_t)a << 18 | (uint32_t)b << 12 | (uint32_t)c << 6 | (uint32_t)d;
        dst[o++] = (unsigned char)(v >> 16);
        dst[o++] = (unsigned char)(v >> 8);
        dst[o++] = (unsigned char)v;
    }
    return (ptrdiff_t)o;
}
