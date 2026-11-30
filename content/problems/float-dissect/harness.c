#include "test.h"
#include "problem.h"

static float from_bits(uint32_t b)
{
    float f;
    memcpy(&f, &b, sizeof f);
    return f;
}

static const char *cls_name(enum fclass c)
{
    switch (c) {
    case FC_ZERO: return "FC_ZERO";
    case FC_SUBNORMAL: return "FC_SUBNORMAL";
    case FC_NORMAL: return "FC_NORMAL";
    case FC_INF: return "FC_INF";
    case FC_NAN: return "FC_NAN";
    }
    return "(invalid)";
}

/* Fills every field with junk first so untouched fields are caught. */
static struct fparts got;
static int expect(uint32_t bits, unsigned sign, unsigned biased, uint32_t frac,
                  enum fclass cls, int exp, uint32_t sig)
{
    memset(&got, 0xa5, sizeof got);
    float_dissect(from_bits(bits), &got);
    if (got.sign != sign) { codele_fail(__LINE__, "0x%08x: sign = %u, want %u", (unsigned)bits, got.sign, sign); return 0; }
    if (got.biased != biased) { codele_fail(__LINE__, "0x%08x: biased = %u, want %u", (unsigned)bits, got.biased, biased); return 0; }
    if (got.fraction != frac) { codele_fail(__LINE__, "0x%08x: fraction = 0x%06x, want 0x%06x", (unsigned)bits, (unsigned)got.fraction, (unsigned)frac); return 0; }
    if (got.cls != cls) { codele_fail(__LINE__, "0x%08x: cls = %s, want %s", (unsigned)bits, cls_name(got.cls), cls_name(cls)); return 0; }
    if (got.exp != exp) { codele_fail(__LINE__, "0x%08x: exp = %d, want %d", (unsigned)bits, got.exp, exp); return 0; }
    if (got.significand != sig) { codele_fail(__LINE__, "0x%08x: significand = 0x%06x, want 0x%06x", (unsigned)bits, (unsigned)got.significand, (unsigned)sig); return 0; }
    return 1;
}
#define EXPECT(...) do { if (!expect(__VA_ARGS__)) return; } while (0)

static void t_one(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    EXPECT(0x3f800000u, 0, 127, 0, FC_NORMAL, 0, 0x800000);
}
static void t_neg(void)   { EXPECT(0xc0d00000u, 1, 129, 0x500000, FC_NORMAL, 2, 0xd00000); }
static void t_tenth(void) { EXPECT(0x3dcccccdu, 0, 123, 0x4ccccd, FC_NORMAL, -4, 0xcccccd); }
static void t_real_floats(void)
{
    /* Real float values, not just bit patterns, to check the memcpy path. */
    struct fparts p;
    float_dissect(1.0f, &p);
    CHECK_INT(p.exp, 0);
    float_dissect(-6.5f, &p);
    CHECK_UINT(p.sign, 1);
    CHECK_INT(p.exp, 2);
    CHECK_UINT(p.significand, 0xd00000);
    float_dissect(3.0e38f, &p);
    CHECK_INT(p.exp, 127);
    float_dissect(0.75f, &p);
    CHECK_INT(p.exp, -1);
    CHECK_UINT(p.significand, 0xc00000);
}
static void t_zeros(void)
{
    EXPECT(0x00000000u, 0, 0, 0, FC_ZERO, 0, 0);
    EXPECT(0x80000000u, 1, 0, 0, FC_ZERO, 0, 0);
}
static void t_inf(void)
{
    EXPECT(0x7f800000u, 0, 255, 0, FC_INF, 0, 0);
    EXPECT(0xff800000u, 1, 255, 0, FC_INF, 0, 0);
}
static void t_nan(void)
{
    EXPECT(0x7fc00000u, 0, 255, 0x400000, FC_NAN, 0, 0);
    EXPECT(0xffc00000u, 1, 255, 0x400000, FC_NAN, 0, 0);
    EXPECT(0x7fffffffu, 0, 255, 0x7fffff, FC_NAN, 0, 0);
    EXPECT(0x7fc00001u, 0, 255, 0x400001, FC_NAN, 0, 0);
}
static void t_extremes(void)
{
    EXPECT(0x7f7fffffu, 0, 254, 0x7fffff, FC_NORMAL, 127, 0xffffff);   /* FLT_MAX */
    EXPECT(0x00800000u, 0, 1, 0, FC_NORMAL, -126, 0x800000);           /* FLT_MIN */
    EXPECT(0x80800000u, 1, 1, 0, FC_NORMAL, -126, 0x800000);
}
static void t_sub_min(void)  { EXPECT(0x00000001u, 0, 0, 1, FC_SUBNORMAL, -149, 0x800000); }
static void t_sub_max(void)  { EXPECT(0x007fffffu, 0, 0, 0x7fffff, FC_SUBNORMAL, -127, 0xfffffe); }
static void t_sub_mid(void)
{
    EXPECT(0x00000200u, 0, 0, 0x200, FC_SUBNORMAL, -140, 0x800000);
    EXPECT(0x80000003u, 1, 0, 3, FC_SUBNORMAL, -148, 0xc00000);
    EXPECT(0x00400000u, 0, 0, 0x400000, FC_SUBNORMAL, -127, 0x800000);
    EXPECT(0x003fffffu, 0, 0, 0x3fffff, FC_SUBNORMAL, -128, 0xfffffc);
}

/* Independent reference for every finite nonzero pattern: find the highest
   set bit of the 24-bit integer M with |x| = M * 2^(e0) and normalise. */
static void t_random(void)
{
    uint32_t r = 0x9e3779b9u;
    int i;
    for (i = 0; i < 3000; i++) {
        uint32_t b, frac, biased, m;
        int e, top;
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        b = r;
        if (i % 3 == 0) b &= 0x807fffffu;  /* force plenty of subnormals */
        frac = b & 0x7fffffu;
        biased = (b >> 23) & 0xffu;
        if (biased == 255 || (biased == 0 && frac == 0)) continue;
        m = biased ? (frac | 0x800000u) : frac;
        e = biased ? (int)biased - 150 : -149;   /* |x| = m * 2^e */
        for (top = 23; !(m >> top); top--) {}
        m <<= 23 - top;
        e += top;                                 /* now |x| = m * 2^(e-23) */
        if (!expect(b, b >> 31, biased, frac, biased ? FC_NORMAL : FC_SUBNORMAL, e, m)) return;
    }
}

TESTS {
    VISIBLE("1.0f", t_one),
    VISIBLE("-6.5f", t_neg),
    VISIBLE("0.1f", t_tenth),
    HIDDEN("float literals passed directly", t_real_floats),
    HIDDEN("+0.0 and -0.0", t_zeros),
    HIDDEN("+inf and -inf", t_inf),
    HIDDEN("NaNs, including negative and payload bits", t_nan),
    HIDDEN("FLT_MAX and FLT_MIN", t_extremes),
    HIDDEN("smallest subnormal 2^-149", t_sub_min),
    HIDDEN("largest subnormal", t_sub_max),
    HIDDEN("subnormal exponent depends on the fraction", t_sub_mid),
    HIDDEN("3000 random normal and subnormal patterns", t_random),
} END_TESTS
