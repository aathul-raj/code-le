#include <stddef.h>
#include <stdint.h>

size_t uleb128_encode(uint64_t value, uint8_t out[10])
{
    size_t n = 0;
    do {
        uint8_t b = value & 0x7f;
        value >>= 7;
        if (value)
            b |= 0x80;
        out[n++] = b;
    } while (value);
    return n;
}

size_t sleb128_encode(int64_t value, uint8_t out[10])
{
    /* Work on the two's complement bits; do the arithmetic shift by hand so
       we never right-shift a negative signed value. */
    uint64_t u = (uint64_t)value;
    uint64_t fill = value < 0 ? ~(~(uint64_t)0 >> 7) : 0;
    size_t n = 0;

    for (;;) {
        uint8_t b = u & 0x7f;
        u = (u >> 7) | fill;
        /* Done when the rest is pure sign and bit 6 already shows that sign. */
        if ((u == 0 && !(b & 0x40)) || (u == ~(uint64_t)0 && (b & 0x40))) {
            out[n++] = b;
            return n;
        }
        out[n++] = b | 0x80;
    }
}

/* Shared loop: gathers up to 10 groups into *raw, reports how many bits were
   filled (7 per byte, capped at 64) and the last byte. Returns bytes used or 0. */
static size_t gather(const uint8_t *in, size_t len, uint64_t *raw, unsigned *shift, uint8_t *last)
{
    uint64_t r = 0;
    unsigned s = 0;
    size_t i;

    for (i = 0; i < len && i < 10; i++) {
        uint8_t b = in[i];
        r |= (uint64_t)(b & 0x7f) << s;   /* s <= 63 here: the 10th group lands at 63 */
        s += 7;
        if (!(b & 0x80)) {
            *raw = r;
            *shift = s > 64 ? 64 : s;
            *last = b;
            return i + 1;
        }
    }
    return 0;   /* truncated, or ten continuation bytes */
}

size_t uleb128_decode(const uint8_t *in, size_t len, uint64_t *value)
{
    uint64_t r;
    unsigned s;
    uint8_t last;
    size_t n = gather(in, len, &r, &s, &last);

    if (n == 0)
        return 0;
    if (n == 10 && last > 0x01)   /* bits 64..69 would be set */
        return 0;
    *value = r;
    return n;
}

size_t sleb128_decode(const uint8_t *in, size_t len, int64_t *value)
{
    uint64_t r;
    unsigned s;
    uint8_t last;
    size_t n = gather(in, len, &r, &s, &last);

    if (n == 0)
        return 0;
    if (n == 10) {
        if (last != 0x00 && last != 0x7f)   /* bits 64..69 must copy bit 63 */
            return 0;
    } else if (last & 0x40) {
        r |= ~(uint64_t)0 << s;            /* sign-extend; s < 64 here */
    }
    /* Convert without relying on implementation-defined narrowing. */
    *value = (r >> 63) ? -(int64_t)(~r) - 1 : (int64_t)r;
    return n;
}
