#include "test.h"

int64_t strtoi64(const char *s, char **endptr, int base, int *overflow);

/* Check value, end offset (from s) and overflow flag. */
static void p_is(const char *s, int base, int64_t want, size_t end, int ovf)
{
    char *e = (char *)0x1;
    int o = 42;
    int64_t v = strtoi64(s, &e, base, &o);
    CHECK_MSG(v == want, "strtoi64(\"%s\", base %d) = %lld, want %lld", s, base, (long long)v, (long long)want);
    CHECK_MSG(e == s + end, "strtoi64(\"%s\", base %d): endptr at offset %lld, want %zu",
              s, base, (long long)(e - s), end);
    CHECK_MSG(o == ovf, "strtoi64(\"%s\", base %d): overflow = %d, want %d", s, base, o, ovf);
}
#define P(s, base, want, end, ovf) do { p_is(s, base, want, end, ovf); if (codele_failed) return; } while (0)

static void t_examples(void)
{
    (void)codele_quote; /* test.h helper unused here; silence -Wunused-function */
    P("  -42abc", 10, -42, 5, 0);
    P("0x1F", 0, 31, 4, 0);
    P("0755", 0, 493, 4, 0);
    P("z", 36, 35, 1, 0);
}
static void t_no_digits(void) { P("  +", 10, 0, 0, 0); P("", 10, 0, 0, 0); P("xyz", 10, 0, 0, 0); }
static void t_bare_0x(void) { P("0x", 0, 0, 1, 0); }
static void t_overflow_pos(void) { P("99999999999999999999", 10, INT64_MAX, 20, 1); }
static void t_no_digits_more(void)
{
    P(" \t\n\v\f\r", 0, 0, 0, 0);
    P("-", 10, 0, 0, 0);
    P("  -x", 0, 0, 0, 0);
    P("+-1", 10, 0, 0, 0);
    P("8", 8, 0, 0, 0);
    P("2", 2, 0, 0, 0);
}
static void t_0x_edges(void)
{
    P("0xg", 16, 0, 1, 0);
    P("0X", 16, 0, 1, 0);
    P("-0x", 0, 0, 2, 0);
    P("0x10", 16, 16, 4, 0);
    P("0X1a", 0, 26, 4, 0);
    P("0x10", 10, 0, 1, 0);
    P("0x10", 36, 42804, 4, 0);  /* x is a digit in base 36: 0*36^3 + 33*36^2 + 1*36 + 0 */
}
static void t_base0_octal(void) { P("010", 0, 8, 3, 0); P("08", 0, 0, 1, 0); P("0", 0, 0, 1, 0); P("-017", 0, -15, 4, 0); P("10", 0, 10, 2, 0); }
static void t_int64_limits(void)
{
    P("9223372036854775807", 10, INT64_MAX, 19, 0);
    P("-9223372036854775808", 10, INT64_MIN, 20, 0);
    P("0x7fffffffffffffff", 0, INT64_MAX, 18, 0);
    P("-0x8000000000000000", 16, INT64_MIN, 19, 0);
    P("-1000000000000000000000000000000000000000000000000000000000000000", 2, INT64_MIN, 65, 0);
}
static void t_just_past(void)
{
    P("9223372036854775808", 10, INT64_MAX, 19, 1);
    P("-9223372036854775809", 10, INT64_MIN, 20, 1);
    P("0x8000000000000000", 16, INT64_MAX, 18, 1);
    P("-0x8000000000000001", 0, INT64_MIN, 19, 1);
}
static void t_overflow_consumes(void)
{
    P("123456789012345678901234567890xyz", 10, INT64_MAX, 30, 1);
    P("  -777777777777777777777777 ", 8, INT64_MIN, 27, 1);
    P("zzzzzzzzzzzzzzz!", 36, INT64_MAX, 15, 1);
}
static void t_bases(void)
{
    P("101", 2, 5, 3, 0);
    P("1012", 2, 5, 3, 0);
    P("ZZ", 36, 1295, 2, 0);
    P("Zz", 36, 1295, 2, 0);
    P("1y2p0ij32e8e7", 36, INT64_MAX, 13, 0);
    P("777", 7, 0, 0, 0);
    P("666", 7, 342, 3, 0);
    P("+0", 10, 0, 2, 0);
    P("-0", 10, 0, 2, 0);
}
static void t_bad_base(void)
{
    P("123", 1, 0, 0, 0);
    P("123", 37, 0, 0, 0);
    P("123", -10, 0, 0, 0);
}
static void t_null_out(void)
{
    char *e;
    int o;
    CHECK(strtoi64("  12x", NULL, 10, NULL) == 12);
    CHECK(strtoi64("99999999999999999999", NULL, 10, NULL) == INT64_MAX);
    CHECK(strtoi64("7", &e, 10, NULL) == 7);
    CHECK(strtoi64("-7", NULL, 10, &o) == -7 && o == 0);
}
static void t_whitespace_stop(void) { P("12 34", 10, 12, 2, 0); P("\n\t 5\n", 10, 5, 4, 0); P("- 5", 10, 0, 0, 0); }

TESTS {
    VISIBLE("examples from the statement", t_examples),
    VISIBLE("no digits: endptr is s", t_no_digits),
    VISIBLE("0x with no hex digit", t_bare_0x),
    VISIBLE("positive overflow clamps", t_overflow_pos),
    HIDDEN("more no-digit inputs", t_no_digits_more),
    HIDDEN("0x prefix edge cases", t_0x_edges),
    HIDDEN("base 0 octal and decimal", t_base0_octal),
    HIDDEN("INT64_MAX and INT64_MIN exactly", t_int64_limits),
    HIDDEN("one past the limits", t_just_past),
    HIDDEN("overflow still consumes all digits", t_overflow_consumes),
    HIDDEN("bases 2, 7, 36 and signed zero", t_bases),
    HIDDEN("invalid base", t_bad_base),
    HIDDEN("NULL endptr and overflow", t_null_out),
    HIDDEN("white space only before the sign", t_whitespace_stop),
} END_TESTS
