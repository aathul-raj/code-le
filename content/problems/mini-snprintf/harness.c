#include "test.h"
#include <limits.h>

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...);

#define CANARY 0x5a
static char b[2048];

static void fill(void) { memset(b, CANARY, sizeof b); }
static int canary_ok(size_t from)
{
    size_t i;
    for (i = from; i < sizeof b; i++)
        if ((unsigned char)b[i] != CANARY) return 0;
    return 1;
}
/* Expected strings are hand-written: these are what C's snprintf prints. */
#define F(want, ...) do { int r_; fill(); r_ = mini_snprintf(b, 64, __VA_ARGS__); \
    CHECK_STR(b, want); CHECK_INT(r_, (int)strlen(want)); } while (0)

static void t_examples(void)
{
    F("42|   42|42   |", "%d|%5d|%-5d|", 42, 42, 42);
    F("-0042 ff", "%05d %x", -42, 255);
    F("[  a][hi  ]", "[%3c][%-4s]", 'a', "hi");
    F("100%", "100%%");
}
static void t_truncate(void)
{
    int r;
    fill();
    r = mini_snprintf(b, 4, "%s", "hello");
    CHECK_INT(r, 5);
    CHECK_STR(b, "hel");
    CHECK_MSG(canary_ok(4), "wrote past cap=4");
}
static void t_cap_zero(void)
{
    fill();
    CHECK_INT(mini_snprintf(NULL, 0, "%d", 12345), 5);
    CHECK_INT(mini_snprintf(b, 0, "abc%s", "def"), 6);
    CHECK_MSG(canary_ok(0), "wrote into a zero-sized buffer");
}
static void t_cap_one(void)
{
    fill();
    CHECK_INT(mini_snprintf(b, 1, "%5d", 7), 5);
    CHECK_INT(b[0], 0);
    CHECK_MSG(canary_ok(1), "wrote past cap=1");
}
static void t_exact_fit(void)
{
    fill();
    CHECK_INT(mini_snprintf(b, 6, "%-5x", 0xabcu), 5);
    CHECK_STR(b, "abc  ");
    CHECK_MSG(canary_ok(6), "wrote past cap=6");
    fill();
    CHECK_INT(mini_snprintf(b, 5, "%-5x", 0xabcu), 5);
    CHECK_STR(b, "abc ");
    CHECK_MSG(canary_ok(5), "wrote past cap=5");
}
static void t_int_limits(void)
{
    F("-2147483648", "%d", (int)INT_MIN);
    F("2147483647", "%d", (int)INT_MAX);
    F("4294967295 ffffffff", "%u %x", (unsigned)UINT_MAX, (unsigned)UINT_MAX);
    F("0 0 0", "%d %u %x", 0, 0u, 0u);
    F("-000000002147483648", "%019d", (int)INT_MIN);
}
static void t_zero_flag(void)
{
    F("-0042", "%05d", -42);
    F("00042", "%05u", 42u);
    F("000ff", "%05x", 255u);
    F("-42  ", "%-05d", -42);
    F("-42  ", "%0-5d", -42);
    F("-42", "%02d", -42);
    F("00000", "%05d", 0);
}
static void t_zero_ignored_for_s_c(void)
{
    F("   hi", "%05s", "hi");
    F("    x", "%05c", 'x');
}
static void t_width_shorter(void)
{
    F("hello", "%3s", "hello");
    F("123456", "%2d", 123456);
    F("-7", "%1d", -7);
}
static void t_null_s(void) { F("(null)", "%s", (char *)NULL); F("  (null)|", "%8s|", (char *)NULL); }
static void t_char_nul(void)
{
    int r;
    fill();
    r = mini_snprintf(b, 64, "a%cb", 0);
    CHECK_INT(r, 3);
    CHECK_MEM(b, "a\0b", 4);
    F("\xe9", "%c", 0x1e9);  /* converted to unsigned char */
}
static void t_mixed(void)
{
    F("x=  -12 y=00ff s=[abc  ] c=Z %", "x=%5d y=%04x s=[%-5s] c=%c %%", -12, 255u, "abc", 'Z');
    F("", "%s", "");
    F("    ", "%4s", "");
    F("", "");
}
static void t_long_output(void)
{
    int r, i;
    fill();
    r = mini_snprintf(b, 300, "%1000d|%-500s|", 5, "x");
    CHECK_INT(r, 1502);
    for (i = 0; i < 299; i++) CHECK_MSG(b[i] == (i == 299 ? '5' : ' '), "b[%d] = 0x%02x", i, (unsigned char)b[i]);
    CHECK_INT(b[299], 0);
    CHECK_MSG(canary_ok(300), "wrote past cap=300");
}

TESTS {
    VISIBLE("examples from the statement", t_examples),
    VISIBLE("truncated output still counts", t_truncate),
    VISIBLE("cap 0 writes nothing", t_cap_zero),
    HIDDEN("cap 1 holds only the NUL", t_cap_one),
    HIDDEN("output exactly fits, and one short", t_exact_fit),
    HIDDEN("INT_MIN, INT_MAX, UINT_MAX, zero", t_int_limits),
    HIDDEN("zero padding goes after the sign", t_zero_flag),
    HIDDEN("0 flag ignored for %s and %c", t_zero_ignored_for_s_c),
    HIDDEN("value longer than width", t_width_shorter),
    HIDDEN("%s of NULL", t_null_s),
    HIDDEN("%c of 0 and of values above 255", t_char_nul),
    HIDDEN("mixed conversions", t_mixed),
    HIDDEN("wide fields truncated by cap", t_long_output),
} END_TESTS
