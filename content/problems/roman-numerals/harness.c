#include "test.h"

int to_roman(int n, char *buf, size_t cap);
int from_roman(const char *s);

#define CANARY 0x5a
static char area[64];

static const char *rom(int n, size_t cap, int *ret)
{
    memset(area, CANARY, sizeof area);
    *ret = to_roman(n, area, cap);
    return area;
}
static int canary_ok(size_t cap)
{
    size_t i;
    for (i = cap; i < sizeof area; i++)
        if ((unsigned char)area[i] != CANARY) return 0;
    return 1;
}
#define ROM(n, want) do { int r_; CHECK_STR(rom(n, 32, &r_), want); \
    CHECK_INT(r_, (int)strlen(want)); } while (0)
#define BAD(s) CHECK_MSG(from_roman(s) == -1, "from_roman(\"%s\") accepted a non-canonical numeral (returned %d)", s, from_roman(s))

static void t_to(void) { ROM(1994, "MCMXCIV"); ROM(4, "IV"); ROM(1, "I"); ROM(3999, "MMMCMXCIX"); }
static void t_from(void) { CHECK_INT(from_roman("MCMXCIV"), 1994); CHECK_INT(from_roman("MMMCMXCIX"), 3999); CHECK_INT(from_roman("I"), 1); }
static void t_repeats(void) { BAD("IIII"); BAD("VV"); BAD("XXXX"); BAD("MMMM"); }
static void t_range(void)
{
    int r;
    rom(0, 32, &r); CHECK_INT(r, -1);
    rom(4000, 32, &r); CHECK_INT(r, -1);
    rom(-5, 32, &r); CHECK_INT(r, -1);
}
static void t_exact_fit(void)
{
    int r;
    CHECK_STR(rom(3888, 16, &r), "MMMDCCCLXXXVIII");
    CHECK_INT(r, 15);
    CHECK_MSG(canary_ok(16), "wrote past cap=16");
}
static void t_too_small(void)
{
    int r;
    rom(3888, 15, &r);
    CHECK_INT(r, -1);
    CHECK_MSG(canary_ok(15), "wrote past cap=15 while failing");
    rom(8, 4, &r);
    CHECK_INT(r, -1);
    CHECK_MSG(canary_ok(4), "wrote past cap=4 while failing");
    rom(1, 0, &r);
    CHECK_INT(r, -1);
    CHECK_MSG(canary_ok(0), "wrote into a zero-sized buffer");
}
static void t_bad_subtractive(void) { BAD("IC"); BAD("IL"); BAD("XM"); BAD("VX"); BAD("IIV"); BAD("XD"); BAD("LC"); BAD("DM"); BAD("IM"); }
static void t_order(void) { BAD("IXI"); BAD("XCX"); BAD("CMD"); BAD("IVI"); BAD("XIIX"); BAD("IXX"); BAD("CDC"); BAD("VIV"); BAD("MCMM"); }
static void t_junk(void) { BAD(""); BAD("mcmxciv"); BAD("X I"); BAD(" X"); BAD("X "); BAD("XA"); BAD("Q"); }
static void t_all_roundtrip(void)
{
    char buf[32];
    int n, r;
    for (n = 1; n <= 3999; n++) {
        r = to_roman(n, buf, sizeof buf);
        CHECK_MSG(r > 0 && (size_t)r == strlen(buf), "to_roman(%d) returned %d", n, r);
        CHECK_MSG(from_roman(buf) == n, "from_roman(\"%s\") = %d, want %d", buf, from_roman(buf), n);
    }
}
static void t_spot(void)
{
    ROM(9, "IX"); ROM(14, "XIV"); ROM(40, "XL"); ROM(90, "XC"); ROM(400, "CD"); ROM(944, "CMXLIV");
    ROM(2024, "MMXXIV"); ROM(3888, "MMMDCCCLXXXVIII"); ROM(1000, "M"); ROM(500, "D");
}
/* Every string of up to 4 roman letters: accepted iff it is canonical. */
static void t_exhaustive(void)
{
    static const char L[] = "IVXLCDM";
    char s[5], buf[32];
    int len, idx[4], i, accepted = 0;
    for (len = 1; len <= 4; len++) {
        int total = 1;
        for (i = 0; i < len; i++) total *= 7;
        for (int k = 0; k < total; k++) {
            int x = k, got, canon;
            for (i = 0; i < len; i++) { idx[i] = x % 7; x /= 7; s[i] = L[idx[i]]; }
            s[len] = '\0';
            got = from_roman(s);
            canon = got >= 1 && got <= 3999 && to_roman(got, buf, sizeof buf) > 0 && strcmp(buf, s) == 0;
            CHECK_MSG(got == -1 || canon, "from_roman(\"%s\") = %d, but that is not canonical", s, got);
            if (got != -1) accepted++;
        }
    }
    /* count canonical numerals of length <= 4 from to_roman itself */
    {
        int want = 0, n;
        for (n = 1; n <= 3999; n++)
            if (to_roman(n, buf, sizeof buf) <= 4) want++;
        CHECK_INT(accepted, want);
    }
}

TESTS {
    VISIBLE("to_roman examples", t_to),
    VISIBLE("from_roman examples", t_from),
    VISIBLE("too many repeats", t_repeats),
    HIDDEN("to_roman outside 1..3999", t_range),
    HIDDEN("longest numeral exactly fills cap", t_exact_fit),
    HIDDEN("cap too small", t_too_small),
    HIDDEN("subtractive pairs the table doesn't use", t_bad_subtractive),
    HIDDEN("digits out of order or mixed forms", t_order),
    HIDDEN("empty, lowercase, spaces, other letters", t_junk),
    HIDDEN("assorted values", t_spot),
    HIDDEN("round trip for all of 1..3999", t_all_roundtrip),
    HIDDEN("every 1-4 letter string", t_exhaustive),
} END_TESTS
