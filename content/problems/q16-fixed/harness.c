#include "test.h"

typedef int32_t q16_t;
q16_t q16_mul(q16_t a, q16_t b);
q16_t q16_div(q16_t a, q16_t b);

#define Q(x) ((q16_t)((x) * 65536))   /* only for small exact constants */
#define MIN32 (-INT32_MAX - 1)

/* Reference: exact quotient and remainder, then round half away from zero. */
static q16_t clamp(int64_t v)
{
    return v > INT32_MAX ? INT32_MAX : v < MIN32 ? MIN32 : (q16_t)v;
}
static q16_t ref_round_div(int64_t num, int64_t den)
{
    int64_t q = num / den, r = num % den;
    int64_t ar = r < 0 ? -r : r, ad = den < 0 ? -den : den;
    if (2 * ar >= ad) q += ((num < 0) != (den < 0)) ? -1 : 1;
    return clamp(q);
}
static q16_t ref_mul(q16_t a, q16_t b) { return ref_round_div((int64_t)a * b, 65536); }
static q16_t ref_div(q16_t a, q16_t b)
{
    if (b == 0) return a > 0 ? INT32_MAX : a < 0 ? MIN32 : 0;
    return ref_round_div((int64_t)a * 65536, b);
}

#define MUL(a, b, want) CHECK_MSG(q16_mul(a, b) == (q16_t)(want), \
    "q16_mul(0x%08x, 0x%08x): got 0x%08x, want 0x%08x", (unsigned)(a), (unsigned)(b), (unsigned)q16_mul(a, b), (unsigned)(q16_t)(want))
#define DIV(a, b, want) CHECK_MSG(q16_div(a, b) == (q16_t)(want), \
    "q16_div(0x%08x, 0x%08x): got 0x%08x, want 0x%08x", (unsigned)(a), (unsigned)(b), (unsigned)q16_div(a, b), (unsigned)(q16_t)(want))

static void t_mul_basic(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    MUL(0x00018000, 0x00020000, 0x00030000);
    MUL((q16_t)0xfffe8000, 0x00020000, (q16_t)0xfffd0000);
    MUL(Q(-2), Q(-3), Q(6));
    MUL(Q(7), 0, 0);
}
static void t_div_basic(void)
{
    DIV(Q(1), Q(3), 0x5555);
    DIV(Q(2), Q(3), 0xaaab);
    DIV(Q(6), Q(-4), (q16_t)0xfffe8000);
    DIV(Q(-9), Q(-3), Q(3));
}
static void t_mul_tie(void)
{
    MUL(1, 0x8000, 1);
    MUL(3, 0x8000, 2);                 /* 1.5 ulp -> 2 */
    MUL(1, 0x7fff, 0);                 /* just under half -> 0 */
    MUL(1, 0x8001, 1);
}
static void t_mul_neg_tie(void)
{
    MUL(-1, 0x8000, -1);
    MUL(1, -0x8000, -1);
    MUL(-3, 0x8000, -2);
    MUL(-5, -0x8000, 3);               /* positive 2.5 -> 3 */
    MUL(-1, 0x7fff, 0);
    MUL(-1, 0x8001, -1);
}
static void t_mul_symmetric(void)
{
    q16_t vals[] = { 1, 3, 0x7fff, 0x8000, 0x8001, 0x12345, 0x10000, 0x7fffffff, 0x2468ace };
    size_t i, j;
    for (i = 0; i < sizeof vals / sizeof vals[0]; i++)
        for (j = 0; j < sizeof vals / sizeof vals[0]; j++) {
            q16_t p = q16_mul(vals[i], vals[j]), n = q16_mul(-vals[i], vals[j]);
            CHECK_MSG(p == INT32_MAX || n == -p,
                      "q16_mul(-a, b) != -q16_mul(a, b) for a=0x%08x b=0x%08x: 0x%08x vs 0x%08x",
                      (unsigned)vals[i], (unsigned)vals[j], (unsigned)n, (unsigned)p);
        }
}
static void t_mul_sat(void)
{
    MUL(Q(200), Q(200), INT32_MAX);
    MUL(Q(-200), Q(200), MIN32);
    MUL(INT32_MAX, INT32_MAX, INT32_MAX);
    MUL(MIN32, MIN32, INT32_MAX);
    MUL(MIN32, INT32_MAX, MIN32);
}
static void t_mul_int32_min(void)
{
    MUL(MIN32, Q(1), MIN32);           /* exactly -32768.0: representable */
    MUL(Q(-128), Q(256), MIN32);
    MUL(MIN32, Q(-1), INT32_MAX);      /* +32768.0 is not */
    MUL(Q(1), MIN32, MIN32);
}
static void t_mul_round_to_min(void)
{
    /* 0x11111111 * 491520 = 2^15 * (2^32 - 1): exactly 2^31 - 0.5 ulp */
    MUL(-0x11111111, 491520, MIN32);   /* rounds to -2^31, which fits */
    MUL(0x11111111, 491520, INT32_MAX);/* rounds to +2^31, which saturates */
}
static void t_div_tie(void)
{
    DIV(1, Q(2), 1);                   /* 0.5 ulp */
    DIV(-1, Q(2), -1);
    DIV(1, Q(-2), -1);
    DIV(3, Q(2), 2);
    DIV(-3, Q(2), -2);
    DIV(-5, Q(-2), 3);
}
static void t_div_zero(void)
{
    DIV(Q(5), 0, INT32_MAX);
    DIV(-1, 0, MIN32);
    DIV(0, 0, 0);
}
static void t_div_sat(void)
{
    DIV(MIN32, Q(-1), INT32_MAX);      /* +32768.0 */
    DIV(MIN32, Q(1), MIN32);
    DIV(Q(1), 1, INT32_MAX);           /* 1 / (1 ulp) = 65536.0 */
    DIV(Q(-1), 1, MIN32);
    DIV(Q(1), 2, INT32_MAX);           /* 1 / (2 ulp) = 32768.0 exactly */
    DIV(Q(-1), 2, MIN32);              /* -32768.0 fits */
    DIV(Q(16384), Q(0.5), INT32_MAX);  /* exactly 32768.0 */
    DIV(Q(-16384), Q(0.5), MIN32);     /* exactly -32768.0, fits */
}
static void t_div_tiny(void)
{
    DIV(1, INT32_MAX, 0);
    DIV(-1, INT32_MAX, 0);
    DIV(INT32_MAX, MIN32, Q(-1) + 0);  /* -(2^31 - 1)/2^31 = -0.99999999953 -> -1.0 */
}
static uint32_t rng = 0x6d2b79f5u;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}
static void t_random(void)
{
    int i;
    for (i = 0; i < 4000; i++) {
        q16_t a = (q16_t)next(), b = (q16_t)next();
        if (i % 4 == 1) a >>= 12;
        if (i % 4 == 2) b >>= 14;
        if (i % 4 == 3) { a >>= 8; b >>= 20; }
        if (i % 8 == 0) b &= ~0x7fff;   /* exact halves show up often */
        MUL(a, b, ref_mul(a, b));
        DIV(a, b, ref_div(a, b));
    }
}

TESTS {
    VISIBLE("multiply examples", t_mul_basic),
    VISIBLE("divide examples", t_div_basic),
    VISIBLE("multiply ties on positive results", t_mul_tie),
    HIDDEN("multiply ties on negative results round away from zero", t_mul_neg_tie),
    HIDDEN("multiply is sign-symmetric", t_mul_symmetric),
    HIDDEN("multiply saturates both ways", t_mul_sat),
    HIDDEN("multiply results at exactly -32768.0", t_mul_int32_min),
    HIDDEN("multiply rounding lands on INT32_MIN or overflows to it", t_mul_round_to_min),
    HIDDEN("divide ties, both signs", t_div_tie),
    HIDDEN("divide by zero", t_div_zero),
    HIDDEN("divide saturates, INT32_MIN / -1.0", t_div_sat),
    HIDDEN("divide results smaller than one ulp", t_div_tiny),
    HIDDEN("4000 random products and quotients", t_random),
} END_TESTS
