#include "test.h"

uint32_t morton_encode(uint16_t x, uint16_t y);
void morton_decode(uint32_t z, uint16_t *x, uint16_t *y);
uint32_t morton_add(uint32_t a, uint32_t b);

/* bit-at-a-time reference */
static uint32_t ref_enc(uint16_t x, uint16_t y)
{
    uint32_t z = 0;
    int i;
    for (i = 0; i < 16; i++) {
        z |= (uint32_t)((x >> i) & 1u) << (2 * i);
        z |= (uint32_t)((y >> i) & 1u) << (2 * i + 1);
    }
    return z;
}
static uint32_t rng = 0x85ebca6bu;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

#define ENC(x, y, want) CHECK_MSG(morton_encode(x, y) == (uint32_t)(want), \
    "morton_encode(0x%04x, 0x%04x): got 0x%08x, want 0x%08x", (unsigned)(x), (unsigned)(y), (unsigned)morton_encode(x, y), (unsigned)(want))
#define ADD(a, b, want) CHECK_MSG(morton_add(a, b) == (uint32_t)(want), \
    "morton_add(0x%08x, 0x%08x): got 0x%08x, want 0x%08x", (unsigned)(a), (unsigned)(b), (unsigned)morton_add(a, b), (unsigned)(want))

static int dec(uint32_t z, unsigned wx, unsigned wy, int line)
{
    uint16_t x = 0x1111, y = 0x2222;
    morton_decode(z, &x, &y);
    if (x != wx || y != wy) {
        codele_fail(line, "morton_decode(0x%08x): got (0x%04x, 0x%04x), want (0x%04x, 0x%04x)",
                    (unsigned)z, (unsigned)x, (unsigned)y, wx, wy);
        return 0;
    }
    return 1;
}
#define DEC(z, x, y) do { if (!dec(z, x, y, __LINE__)) return; } while (0)

static void t_enc_examples(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    ENC(3, 0, 0x5);
    ENC(0, 1, 0x2);
    ENC(5, 3, 0x1b);
    ENC(0x1234, 0x5678, 0x232c2f90u);
}
static void t_dec_examples(void)
{
    DEC(0xaaaaaaaau, 0, 0xffff);
    DEC(0x1b, 5, 3);
    DEC(0x232c2f90u, 0x1234, 0x5678);
}
static void t_add_examples(void)
{
    ADD(0x5, 0x5, 0x14);
    ADD(0x55555577u, 0x1, 0x22);
}
static void t_enc_full(void)
{
    ENC(0xffff, 0, 0x55555555u);
    ENC(0, 0xffff, 0xaaaaaaaau);
    ENC(0xffff, 0xffff, 0xffffffffu);
    ENC(0x8000, 0, 0x40000000u);
    ENC(0, 0x8000, 0x80000000u);
    ENC(0xbeef, 0xcafe, 0xe5dcfefdu);
}
static void t_dec_edges(void)
{
    DEC(0, 0, 0);
    DEC(0xffffffffu, 0xffff, 0xffff);
    DEC(0x55555555u, 0xffff, 0);
    DEC(0x80000000u, 0, 0x8000);
    DEC(0x40000000u, 0x8000, 0);
}
static void t_random_enc(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t r = next();
        uint16_t x = (uint16_t)r, y = (uint16_t)(r >> 16);
        ENC(x, y, ref_enc(x, y));
    }
}
static void t_roundtrip(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t z = next();
        uint16_t x, y;
        morton_decode(z, &x, &y);
        CHECK_MSG(morton_encode(x, y) == z, "encode(decode(0x%08x)) = 0x%08x", (unsigned)z, (unsigned)morton_encode(x, y));
    }
}
static void t_add_carry(void)
{
    ADD(morton_encode(1, 0), morton_encode(1, 0), morton_encode(2, 0));
    ADD(morton_encode(0, 1), morton_encode(0, 1), morton_encode(0, 2));
    ADD(morton_encode(0x7fff, 3), morton_encode(1, 4), morton_encode(0x8000, 7));
    ADD(morton_encode(0x00ff, 0x00ff), morton_encode(1, 1), morton_encode(0x0100, 0x0100));
}
static void t_add_wrap_x(void)
{
    ADD(morton_encode(0xffff, 5), morton_encode(1, 0), morton_encode(0, 5));
    ADD(morton_encode(0xffff, 0), morton_encode(0xffff, 0), morton_encode(0xfffe, 0));
    ADD(morton_encode(0x8000, 0x1234), morton_encode(0x8000, 0), morton_encode(0, 0x1234));
}
static void t_add_wrap_y(void)
{
    ADD(morton_encode(9, 0xffff), morton_encode(0, 1), morton_encode(9, 0));
    ADD(0xffffffffu, morton_encode(1, 1), 0);
    ADD(0xffffffffu, 0xffffffffu, morton_encode(0xfffe, 0xfffe));
}
static void t_add_random(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t r = next(), s = next();
        uint16_t ax = (uint16_t)r, ay = (uint16_t)(r >> 16), bx = (uint16_t)s, by = (uint16_t)(s >> 16);
        if (i % 3 == 0) { bx &= 0xff; by &= 0xf; }
        ADD(ref_enc(ax, ay), ref_enc(bx, by), ref_enc((uint16_t)(ax + bx), (uint16_t)(ay + by)));
    }
}

TESTS {
    VISIBLE("encode examples", t_enc_examples),
    VISIBLE("decode examples", t_dec_examples),
    VISIBLE("add examples", t_add_examples),
    HIDDEN("encode with all-ones and top bits", t_enc_full),
    HIDDEN("decode 0, all ones, top bits", t_dec_edges),
    HIDDEN("encode 5000 random points", t_random_enc),
    HIDDEN("decode then encode is the identity", t_roundtrip),
    HIDDEN("add carries across coordinate bits", t_add_carry),
    HIDDEN("add wraps x without touching y", t_add_wrap_x),
    HIDDEN("add wraps y without touching x", t_add_wrap_y),
    HIDDEN("add 5000 random point pairs", t_add_random),
} END_TESTS
