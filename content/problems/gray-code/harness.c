#include "test.h"

uint32_t to_gray(uint32_t n);
uint32_t from_gray(uint32_t g);
uint32_t gray_next(uint32_t g);

static uint32_t ref_from(uint32_t g)
{
    uint32_t n = 0, acc = 0;
    int i;
    for (i = 31; i >= 0; i--) {
        acc ^= (g >> i) & 1u;
        n |= acc << i;
    }
    return n;
}
static int popcount(uint32_t x)
{
    int c = 0;
    while (x) { x &= x - 1; c++; }
    return c;
}
static uint32_t rng = 0x1b873593u;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

#define EQ(expr, want) CHECK_MSG((expr) == (uint32_t)(want), "%s: got 0x%08x, want 0x%08x", #expr, (unsigned)(expr), (unsigned)(want))

static void t_small(void)
{
    static const uint32_t seq[8] = { 0, 1, 3, 2, 6, 7, 5, 4 };
    uint32_t i;
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    for (i = 0; i < 8; i++) {
        EQ(to_gray(i), seq[i]);
        EQ(from_gray(seq[i]), i);
    }
}
static void t_examples(void)
{
    EQ(to_gray(5), 7);
    EQ(to_gray(0xffffffffu), 0x80000000u);
    EQ(from_gray(7), 5);
    EQ(gray_next(2), 6);
}
static void t_from_top(void)
{
    EQ(from_gray(0x80000000u), 0xffffffffu);
    EQ(from_gray(0x00010000u), 0x0001ffffu);
    EQ(from_gray(0xc0000000u), 0x80000000u);
    EQ(from_gray(0xffffffffu), 0xaaaaaaaau);
}
static void t_to_edges(void)
{
    EQ(to_gray(0), 0);
    EQ(to_gray(0x80000000u), 0xc0000000u);
    EQ(to_gray(0xaaaaaaaau), 0xffffffffu);
    EQ(to_gray(0x7fffffffu), 0x40000000u);
}
static void t_wrap(void)
{
    EQ(gray_next(0x80000000u), 0);
    EQ(gray_next(0), 1);
    EQ(gray_next(0x40000000u), 0xc0000000u);   /* middle of the sequence */
}
static void t_roundtrip(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t n = next();
        CHECK_MSG(from_gray(to_gray(n)) == n, "from_gray(to_gray(0x%08x)) = 0x%08x", (unsigned)n, (unsigned)from_gray(to_gray(n)));
        CHECK_MSG(from_gray(n) == ref_from(n), "from_gray(0x%08x): got 0x%08x, want 0x%08x", (unsigned)n, (unsigned)from_gray(n), (unsigned)ref_from(n));
    }
}
static void t_one_bit(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t g = to_gray(next()), h = gray_next(g);
        CHECK_MSG(popcount(g ^ h) == 1, "gray_next(0x%08x) = 0x%08x differs in %d bits", (unsigned)g, (unsigned)h, popcount(g ^ h));
        CHECK_MSG(from_gray(h) == from_gray(g) + 1, "gray_next(0x%08x) = 0x%08x is not the next position", (unsigned)g, (unsigned)h);
    }
}
static void t_walk(void)
{
    uint32_t g = 0, i;
    for (i = 1; i <= 70000; i++) {
        g = gray_next(g);
        CHECK_MSG(g == (i ^ (i >> 1)), "after %u steps from 0: got 0x%08x, want 0x%08x", (unsigned)i, (unsigned)g, (unsigned)(i ^ (i >> 1)));
    }
}
static void t_walk_high(void)
{
    /* walk across the point where bit 16 and above start changing */
    uint32_t start = 0xfffff000u, g = to_gray(start), i;
    for (i = 1; i <= 8192; i++) {
        uint32_t n = start + i;
        g = gray_next(g);
        CHECK_MSG(g == (n ^ (n >> 1)), "gray_next from position 0x%08x: got 0x%08x, want 0x%08x", (unsigned)(n - 1), (unsigned)g, (unsigned)(n ^ (n >> 1)));
    }
}

TESTS {
    VISIBLE("3-bit sequence", t_small),
    VISIBLE("examples", t_examples),
    HIDDEN("from_gray with high bits set", t_from_top),
    HIDDEN("to_gray edge values", t_to_edges),
    HIDDEN("gray_next wraps from 0x80000000 to 0", t_wrap),
    HIDDEN("5000 random round trips", t_roundtrip),
    HIDDEN("gray_next changes exactly one bit", t_one_bit),
    HIDDEN("walk the first 70000 codes", t_walk),
    HIDDEN("walk across the 32-bit wrap", t_walk_high),
} END_TESTS
