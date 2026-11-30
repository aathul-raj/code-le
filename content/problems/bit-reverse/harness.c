#include "test.h"

uint32_t reverse_bits(uint32_t x);
int ctz32(uint32_t x);

/* Slow but obviously correct references. */
static uint32_t ref_rev(uint32_t x)
{
    uint32_t r = 0;
    int i;
    for (i = 0; i < 32; i++)
        if (x & ((uint32_t)1 << i)) r |= (uint32_t)1 << (31 - i);
    return r;
}

static int ref_ctz(uint32_t x)
{
    int n = 0;
    while (n < 32 && !(x & ((uint32_t)1 << n))) n++;
    return n;
}

static uint32_t rng = 0x2545f491u;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static void t_examples(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    CHECK_UINT(reverse_bits(0x00000001u), 0x80000000u);
    CHECK_UINT(reverse_bits(0x0000000fu), 0xf0000000u);
    CHECK_UINT(reverse_bits(0x12345678u), 0x1e6a2c48u);
}
static void t_ctz_examples(void)
{
    CHECK_INT(ctz32(0x8u), 3);
    CHECK_INT(ctz32(0x80000000u), 31);
    CHECK_INT(ctz32(1u), 0);
}
static void t_rev_edges(void)
{
    CHECK_UINT(reverse_bits(0), 0);
    CHECK_UINT(reverse_bits(0xffffffffu), 0xffffffffu);
    CHECK_UINT(reverse_bits(0x80000000u), 1);
}
static void t_rev_halves(void)
{
    CHECK_UINT(reverse_bits(0x0000ffffu), 0xffff0000u);
    CHECK_UINT(reverse_bits(0x00ff00ffu), 0xff00ff00u);
    CHECK_UINT(reverse_bits(0xaaaaaaaau), 0x55555555u);
}
static void t_rev_asym(void)
{
    CHECK_UINT(reverse_bits(0x00000006u), 0x60000000u);
    CHECK_UINT(reverse_bits(0xdeadbeefu), 0xf77db57bu);
    CHECK_UINT(reverse_bits(0x80000001u), 0x80000001u);
}
static void t_rev_involution(void)
{
    int i;
    for (i = 0; i < 2000; i++) {
        uint32_t x = next();
        CHECK_MSG(reverse_bits(reverse_bits(x)) == x, "reverse_bits twice did not give back 0x%08x", (unsigned)x);
    }
}
static void t_rev_random(void)
{
    int i;
    for (i = 0; i < 2000; i++) {
        uint32_t x = next();
        uint32_t g = reverse_bits(x), w = ref_rev(x);
        CHECK_MSG(g == w, "reverse_bits(0x%08x): got 0x%08x, want 0x%08x", (unsigned)x, (unsigned)g, (unsigned)w);
    }
}
static void t_ctz_zero(void) { CHECK_INT(ctz32(0), 32); }
static void t_ctz_every_bit(void)
{
    int i;
    for (i = 0; i < 32; i++) {
        uint32_t x = (uint32_t)1 << i;
        CHECK_MSG(ctz32(x) == i, "ctz32(0x%08x): got %d, want %d", (unsigned)x, ctz32(x), i);
        CHECK_MSG(ctz32(0xffffffffu << i) == i, "ctz32(0x%08x): got %d, want %d",
                  (unsigned)(0xffffffffu << i), ctz32(0xffffffffu << i), i);
    }
}
static void t_ctz_random(void)
{
    int i;
    for (i = 0; i < 2000; i++) {
        uint32_t x = next() << (i % 32);
        CHECK_MSG(ctz32(x) == ref_ctz(x), "ctz32(0x%08x): got %d, want %d", (unsigned)x, ctz32(x), ref_ctz(x));
    }
}

TESTS {
    VISIBLE("reverse_bits examples", t_examples),
    VISIBLE("ctz32 examples", t_ctz_examples),
    HIDDEN("reverse 0, all ones, top bit", t_rev_edges),
    HIDDEN("reverse half and byte patterns", t_rev_halves),
    HIDDEN("reverse asymmetric words", t_rev_asym),
    HIDDEN("reversing twice is the identity", t_rev_involution),
    HIDDEN("reverse 2000 random words", t_rev_random),
    HIDDEN("ctz32 of zero is 32", t_ctz_zero),
    HIDDEN("ctz32 of every single bit and mask", t_ctz_every_bit),
    HIDDEN("ctz32 of 2000 random words", t_ctz_random),
} END_TESTS
