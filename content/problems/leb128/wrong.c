/* Plausible bug: enforces the 10-byte limit but never checks the 10th byte,
   so values that overflow 64 bits silently lose their top bits instead of
   being rejected. */
#include <stddef.h>
#include <stdint.h>

size_t uleb128_encode(uint64_t value, uint8_t out[10])
{
    size_t n = 0;
    do {
        uint8_t b = value & 0x7f;
        value >>= 7;
        if (value) b |= 0x80;
        out[n++] = b;
    } while (value);
    return n;
}

size_t sleb128_encode(int64_t value, uint8_t out[10])
{
    uint64_t u = (uint64_t)value;
    uint64_t fill = value < 0 ? ~(~(uint64_t)0 >> 7) : 0;
    size_t n = 0;
    for (;;) {
        uint8_t b = u & 0x7f;
        u = (u >> 7) | fill;
        if ((u == 0 && !(b & 0x40)) || (u == ~(uint64_t)0 && (b & 0x40))) {
            out[n++] = b;
            return n;
        }
        out[n++] = b | 0x80;
    }
}

size_t uleb128_decode(const uint8_t *in, size_t len, uint64_t *value)
{
    uint64_t r = 0;
    size_t i;
    for (i = 0; i < len && i < 10; i++) {
        r |= (uint64_t)(in[i] & 0x7f) << (7 * i);
        if (!(in[i] & 0x80)) { *value = r; return i + 1; }
    }
    return 0;
}

size_t sleb128_decode(const uint8_t *in, size_t len, int64_t *value)
{
    uint64_t r = 0;
    size_t i;
    for (i = 0; i < len && i < 10; i++) {
        unsigned s = 7 * (unsigned)i;
        r |= (uint64_t)(in[i] & 0x7f) << s;
        if (!(in[i] & 0x80)) {
            if (s + 7 < 64 && (in[i] & 0x40)) r |= ~(uint64_t)0 << (s + 7);
            *value = (r >> 63) ? -(int64_t)(~r) - 1 : (int64_t)r;
            return i + 1;
        }
    }
    return 0;
}
