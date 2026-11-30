#include "test.h"

char *itoa_base(int64_t value, int base, char *buf, size_t cap);

/* Canary bytes after the usable region catch writes past cap. */
#define CANARY 0x5a
static char area[128];

static const char *fmt(int64_t v, int base, size_t cap)
{
    memset(area, CANARY, sizeof area);
    return itoa_base(v, base, area, cap);
}

static int canary_ok(size_t cap)
{
    size_t i;
    for (i = cap; i < sizeof area; i++)
        if ((unsigned char)area[i] != CANARY) return 0;
    return 1;
}

static void t_hex(void)      { CHECK_STR(fmt(255, 16, 16), "ff"); }
static void t_neg_bin(void)  { CHECK_STR(fmt(-10, 2, 16), "-1010"); }
static void t_b36(void)      { CHECK_STR(fmt(1295, 36, 16), "zz"); }
static void t_zero(void)     { CHECK_STR(fmt(0, 7, 16), "0"); }
static void t_bad_base(void)
{
    CHECK(fmt(7, 1, 16) == NULL);
    CHECK(fmt(7, 37, 16) == NULL);
    CHECK(fmt(7, -16, 16) == NULL);
}
static void t_exact_fit(void)
{
    CHECK_STR(fmt(255, 16, 3), "ff");
    CHECK_MSG(canary_ok(3), "wrote past cap=3");
}
static void t_too_small(void)
{
    CHECK(fmt(255, 16, 2) == NULL);
    CHECK_MSG(canary_ok(2), "wrote past cap=2 while failing");
    CHECK(fmt(-5, 10, 2) == NULL);
    CHECK_MSG(canary_ok(2), "wrote past cap=2 for a negative number");
    CHECK(fmt(0, 10, 0) == NULL);
    CHECK_MSG(canary_ok(0), "wrote into a zero-sized buffer");
}
static void t_max_bin(void)
{
    CHECK_STR(fmt(INT64_MAX, 2, 128), "111111111111111111111111111111111111111111111111111111111111111");
}
static void t_min_dec(void)  { CHECK_STR(fmt(INT64_MIN, 10, 64), "-9223372036854775808"); }
static void t_min_hex(void)  { CHECK_STR(fmt(INT64_MIN, 16, 64), "-8000000000000000"); }
static void t_min_bin(void)
{
    CHECK_STR(fmt(INT64_MIN, 2, 128), "-1000000000000000000000000000000000000000000000000000000000000000");
}
static void t_min_fit(void)
{
    CHECK_STR(fmt(INT64_MIN, 10, 21), "-9223372036854775808");
    CHECK(fmt(INT64_MIN, 10, 20) == NULL);
    CHECK_MSG(canary_ok(20), "wrote past cap=20");
}
static void t_neg_one(void)  { CHECK_STR(fmt(-1, 36, 8), "-1"); }
static void t_b36_big(void)  { CHECK_STR(fmt(INT64_MAX, 36, 64), "1y2p0ij32e8e7"); }

TESTS {
    VISIBLE("255 in base 16", t_hex),
    VISIBLE("-10 in base 2", t_neg_bin),
    VISIBLE("1295 in base 36", t_b36),
    VISIBLE("bases outside [2, 36]", t_bad_base),
    HIDDEN("zero", t_zero),
    HIDDEN("result exactly fills cap", t_exact_fit),
    HIDDEN("cap too small", t_too_small),
    HIDDEN("INT64_MAX in base 2", t_max_bin),
    HIDDEN("INT64_MIN in base 10", t_min_dec),
    HIDDEN("INT64_MIN in base 16", t_min_hex),
    HIDDEN("INT64_MIN in base 2", t_min_bin),
    HIDDEN("INT64_MIN exact fit", t_min_fit),
    HIDDEN("-1 in base 36", t_neg_one),
    HIDDEN("INT64_MAX in base 36", t_b36_big),
} END_TESTS
