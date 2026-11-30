#include "test.h"

int64_t sat_add64(int64_t a, int64_t b);
int64_t sat_sub64(int64_t a, int64_t b);
int64_t sat_mul64(int64_t a, int64_t b);

#define MAX INT64_MAX
#define MIN (-INT64_MAX - 1)   /* see NOTES in problem.md */
#define P2(k) ((int64_t)1 << (k))

#define EQ(expr, want) do { int64_t g_ = (expr), w_ = (want); \
    CHECK_MSG(g_ == w_, "%s: got %lld, want %lld", #expr, (long long)g_, (long long)w_); } while (0)

/* Reference implementations built on 128-bit arithmetic emulated with
   unsigned 64-bit halves: sign-magnitude compare against the limits. */
static int64_t from_mag(int neg, uint64_t hi, uint64_t lo)
{
    if (neg) {
        if (hi || lo > ((uint64_t)1 << 63)) return MIN;
        return lo == ((uint64_t)1 << 63) ? MIN : -(int64_t)lo;
    }
    if (hi || lo > (uint64_t)MAX) return MAX;
    return (int64_t)lo;
}
static uint64_t mag(int64_t x) { return x < 0 ? (uint64_t)0 - (uint64_t)x : (uint64_t)x; }
static int64_t ref_mul(int64_t a, int64_t b)
{
    uint64_t x = mag(a), y = mag(b);
    uint64_t x0 = x & 0xffffffffu, x1 = x >> 32, y0 = y & 0xffffffffu, y1 = y >> 32;
    uint64_t p00 = x0 * y0, p01 = x0 * y1, p10 = x1 * y0, p11 = x1 * y1;
    uint64_t mid = (p00 >> 32) + (p01 & 0xffffffffu) + (p10 & 0xffffffffu);
    uint64_t lo = (p00 & 0xffffffffu) | (mid << 32);
    uint64_t hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
    return from_mag((a < 0) != (b < 0) && (x && y), hi, lo);
}
/* a + b as a 65-bit sign-magnitude value */
static int64_t ref_add(int64_t a, int64_t b)
{
    uint64_t ua = mag(a), ub = mag(b);
    if ((a < 0) == (b < 0)) {
        uint64_t s = ua + ub;
        return from_mag(a < 0, s < ua, s);
    }
    if (ua >= ub) return from_mag(a < 0, 0, ua - ub);
    return from_mag(b < 0, 0, ub - ua);
}
static int64_t ref_sub(int64_t a, int64_t b)
{
    /* a - b = a + (-b), with -b represented as a sign and magnitude */
    uint64_t ua = mag(a), ub = mag(b);
    int nb = !(b < 0) && b != 0;
    if ((a < 0) == nb) {
        uint64_t s = ua + ub;
        return from_mag(a < 0, s < ua, s);
    }
    if (ua >= ub) return from_mag(a < 0, 0, ua - ub);
    return from_mag(nb, 0, ub - ua);
}

static void t_add(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    EQ(sat_add64(2, 3), 5);
    EQ(sat_add64(MAX, 1), MAX);
    EQ(sat_add64(MIN, -1), MIN);
    EQ(sat_add64(MAX, MIN), -1);
}
static void t_sub(void)
{
    EQ(sat_sub64(2, 3), -1);
    EQ(sat_sub64(MIN, 1), MIN);
    EQ(sat_sub64(-1, MIN), MAX);
}
static void t_mul(void)
{
    EQ(sat_mul64(-6, 7), -42);
    EQ(sat_mul64(P2(32), P2(31)), MAX);
    EQ(sat_mul64(-P2(32), P2(31)), MIN);
    EQ(sat_mul64(MIN, -1), MAX);
}
static void t_add_edges(void)
{
    EQ(sat_add64(MAX, 0), MAX);
    EQ(sat_add64(MIN, 0), MIN);
    EQ(sat_add64(MAX, MAX), MAX);
    EQ(sat_add64(MIN, MIN), MIN);
    EQ(sat_add64(MAX - 5, 5), MAX);
    EQ(sat_add64(MAX - 5, 6), MAX);
    EQ(sat_add64(MIN + 5, -5), MIN);
    EQ(sat_add64(MIN + 5, -6), MIN);
    EQ(sat_add64(-1, MIN + 1), MIN);
}
static void t_sub_min(void)
{
    EQ(sat_sub64(0, MIN), MAX);
    EQ(sat_sub64(5, MIN), MAX);
    EQ(sat_sub64(-2, MIN), MAX - 1);
    EQ(sat_sub64(MIN, MIN), 0);
    EQ(sat_sub64(MAX, MIN), MAX);
}
static void t_sub_edges(void)
{
    EQ(sat_sub64(MAX, -1), MAX);
    EQ(sat_sub64(MIN, MAX), MIN);
    EQ(sat_sub64(MAX, MAX), 0);
    EQ(sat_sub64(0, MAX), MIN + 1);
    EQ(sat_sub64(-2, MAX), MIN);
    EQ(sat_sub64(MIN + 1, 1), MIN);
}
static void t_mul_min(void)
{
    EQ(sat_mul64(MIN, 1), MIN);
    EQ(sat_mul64(1, MIN), MIN);
    EQ(sat_mul64(-1, MIN), MAX);
    EQ(sat_mul64(MIN, 0), 0);
    EQ(sat_mul64(0, MIN), 0);
    EQ(sat_mul64(MIN, 2), MIN);
    EQ(sat_mul64(MIN, -2), MAX);
    EQ(sat_mul64(MIN, MIN), MAX);
    EQ(sat_mul64(P2(31), -P2(32)), MIN);
    EQ(sat_mul64(-P2(31), -P2(32)), MAX);
}
static void t_mul_edges(void)
{
    EQ(sat_mul64(MAX, -1), -MAX);
    EQ(sat_mul64(MAX, 1), MAX);
    EQ(sat_mul64(MAX, MAX), MAX);
    EQ(sat_mul64(MAX, -2), MIN);
    EQ(sat_mul64(3037000499LL, 3037000499LL), 9223372030926249001LL);
    EQ(sat_mul64(3037000500LL, 3037000500LL), MAX);
    EQ(sat_mul64(-3037000500LL, 3037000500LL), MIN);
    EQ(sat_mul64(P2(62), 2), MAX);
    EQ(sat_mul64(-P2(62), 2), MIN);
    EQ(sat_mul64(P2(62), -2), MIN);
    EQ(sat_mul64(4611686018427387904LL - 1, 2), MAX - 1);
}
static uint64_t rng = 0x2545f4914f6cdd1dull;
static int64_t next(void)
{
    int sh;
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    sh = (int)(rng % 64);
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return (int64_t)(rng >> 1 >> (sh / 2)) * ((rng & 1) ? -1 : 1) - (sh == 63);
}
static void t_random(void)
{
    int i;
    for (i = 0; i < 5000; i++) {
        int64_t a = next(), b = next();
        EQ(sat_add64(a, b), ref_add(a, b));
        EQ(sat_sub64(a, b), ref_sub(a, b));
        EQ(sat_mul64(a, b), ref_mul(a, b));
    }
}

TESTS {
    VISIBLE("add examples", t_add),
    VISIBLE("sub examples", t_sub),
    VISIBLE("mul examples", t_mul),
    HIDDEN("add near both limits", t_add_edges),
    HIDDEN("subtracting INT64_MIN", t_sub_min),
    HIDDEN("sub near both limits", t_sub_edges),
    HIDDEN("mul with INT64_MIN", t_mul_min),
    HIDDEN("mul at the square-root and power-of-two boundaries", t_mul_edges),
    HIDDEN("5000 random operand pairs", t_random),
} END_TESTS
