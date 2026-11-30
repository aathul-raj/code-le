#include "test.h"

uint32_t isqrt64(uint64_t n);

/* r is correct iff r*r <= n < (r+1)^2, with care for r = 2^32 - 1. */
static int is_root(uint64_t n, uint32_t r)
{
    uint64_t r2 = (uint64_t)r * r, r1 = (uint64_t)r + 1;
    if (r2 > n) return 0;
    if (r == 0xffffffffu) return 1;          /* (r+1)^2 = 2^64 > every n */
    return r1 * r1 > n;
}

#define ROOT(n, want) do { uint64_t n_ = (n); uint32_t g_ = isqrt64(n_); \
    CHECK_MSG(g_ == (uint32_t)(want), "isqrt64(%llu): got %u, want %u", (unsigned long long)n_, (unsigned)g_, (unsigned)(want)); } while (0)

static void t_small(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    ROOT(0, 0);
    ROOT(1, 1);
    ROOT(2, 1);
    ROOT(3, 1);
    ROOT(4, 2);
    ROOT(15, 3);
    ROOT(16, 4);
    ROOT(1000000, 1000);
}
static void t_max(void) { ROOT(UINT64_MAX, 0xffffffffu); }
static void t_below_max_square(void)
{
    ROOT(18446744065119617025ull, 4294967295u);       /* (2^32-1)^2 */
    ROOT(18446744065119617024ull, 4294967294u);       /* (2^32-1)^2 - 1 */
}
static void t_first_1000(void)
{
    uint64_t n;
    for (n = 0; n < 1000; n++)
        CHECK_MSG(is_root(n, isqrt64(n)), "isqrt64(%llu) = %u is wrong", (unsigned long long)n, (unsigned)isqrt64(n));
}
static void t_2p53(void)
{
    /* the first place a double can no longer tell k*k - 1 from k*k */
    ROOT(4503599761588224ull, 67108864u);              /* (2^26+1)^2 - 1 */
    ROOT(4503599761588225ull, 67108865u);
    ROOT(9007199515875288ull, 94906266u);
    ROOT(9007199254740992ull, 94906265u);              /* 2^53 */
}
static void t_2p63(void)
{
    ROOT(9223372036854775807ull, 3037000499u);         /* INT64_MAX */
    ROOT(9223372036854775808ull, 3037000499u);         /* 2^63 */
    ROOT(9223372030926249000ull, 3037000498u);         /* 3037000499^2 - 1 */
    ROOT(9223372030926249001ull, 3037000499u);
    ROOT(9223372037000249999ull, 3037000499u);         /* 3037000500^2 - 1 */
    ROOT(9223372037000250000ull, 3037000500u);
}
static void t_powers(void)
{
    int k;
    for (k = 0; k < 32; k++) {
        uint64_t p = (uint64_t)1 << (2 * k);
        ROOT(p, (uint32_t)1 << k);
        if (k) ROOT(p - 1, ((uint32_t)1 << k) - 1);
    }
}
static void t_big_squares(void)
{
    /* k*k and k*k - 1 for the 2000 largest k: all beyond double precision */
    uint32_t k;
    for (k = 0xffffffffu; k > 0xffffffffu - 2000; k--) {
        uint64_t sq = (uint64_t)k * k;
        ROOT(sq, k);
        ROOT(sq - 1, k - 1);
        ROOT(sq + 2 * (uint64_t)k, k);                  /* (k+1)^2 - 1 */
    }
}
static void t_random(void)
{
    uint64_t x = 0x9e3779b97f4a7c15ull;
    int i;
    for (i = 0; i < 20000; i++) {
        uint64_t n;
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        n = x >> (i % 64);
        CHECK_MSG(is_root(n, isqrt64(n)), "isqrt64(%llu) = %u is wrong", (unsigned long long)n, (unsigned)isqrt64(n));
    }
}
static void t_random_near_squares(void)
{
    uint64_t x = 0xd1b54a32d192ed03ull;
    int i;
    for (i = 0; i < 5000; i++) {
        uint32_t k;
        uint64_t sq;
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        k = (uint32_t)(x >> 32) | 0x04000000u;          /* k >= 2^26 */
        sq = (uint64_t)k * k;
        ROOT(sq, k);
        ROOT(sq - 1, k - 1);
    }
}

TESTS {
    VISIBLE("small values", t_small),
    VISIBLE("UINT64_MAX", t_max),
    VISIBLE("largest square and one below it", t_below_max_square),
    HIDDEN("every n below 1000", t_first_1000),
    HIDDEN("just below squares near 2^53", t_2p53),
    HIDDEN("around 2^63", t_2p63),
    HIDDEN("powers of four and one below", t_powers),
    HIDDEN("the 2000 largest squares, and their neighbours", t_big_squares),
    HIDDEN("20000 random values", t_random),
    HIDDEN("5000 random large squares minus one", t_random_near_squares),
} END_TESTS
