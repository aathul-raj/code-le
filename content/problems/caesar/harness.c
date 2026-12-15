#include "test.h"
#include <limits.h>

void caesar(char s[], int shift);
void letter_counts(const char s[], int counts[26]);

static char buf[512];

static const char *shifted(const char *s, int k)
{
    strcpy(buf, s);
    caesar(buf, k);
    return buf;
}

/* counts lives between guard words so out-of-range writes are caught */
static int area[40];
#define GUARD (-123456)
static int *counts_of(const char *s)
{
    int i;
    for (i = 0; i < 40; i++) area[i] = GUARD;
    letter_counts(s, area + 7);
    return area + 7;
}
static int guards_ok(void)
{
    int i;
    for (i = 0; i < 7; i++) if (area[i] != GUARD) return 0;
    for (i = 33; i < 40; i++) if (area[i] != GUARD) return 0;
    return 1;
}

static void t_hello(void) { CHECK_STR(shifted("Hello, World!", 3), "Khoor, Zruog!"); }
static void t_wrap(void) { CHECK_STR(shifted("xyz", 2), "zab"); }
static void t_counts(void)
{
    int *c = counts_of("Banana!");
    CHECK_INT(c[0], 3);
    CHECK_INT(c[1], 1);
    CHECK_INT(c[13], 2);
    CHECK_INT(c[25], 0);
}
static void t_negative(void)
{
    CHECK_STR(shifted("abc", -1), "zab");
    CHECK_STR(shifted("ABC", -3), "XYZ");
    CHECK_STR(shifted("Khoor, Zruog!", -3), "Hello, World!");
}
static void t_big(void)
{
    CHECK_STR(shifted("abc", 27), "bcd");
    CHECK_STR(shifted("abc", 26 * 1000), "abc");
    CHECK_STR(shifted("abc", -26 * 1000 - 1), "zab");
}
static void t_extreme(void)
{
    /* INT_MAX = 26 * 82595524 + 23, INT_MIN = -(26 * 82595524) - 24 */
    CHECK_STR(shifted("abc", INT_MAX), "xyz");
    CHECK_STR(shifted("abc", INT_MIN), "cde");
}
static void t_untouched(void)
{
    CHECK_STR(shifted("0123456789 .,;:!?@[`{~", 5), "0123456789 .,;:!?@[`{~");
    CHECK_STR(shifted("", 5), "");
}
static void t_high_bytes(void)
{
    CHECK_STR(shifted("Caf\xc3\xa9 cr\xc3\xa8me", 1), "Dbg\xc3\xa9 ds\xc3\xa8nf");
    CHECK_STR(shifted("\x80\xff\xe1", 7), "\x80\xff\xe1");
}
static void t_round_trip(void)
{
    static const char *s = "The Quick Brown Fox Jumps Over The Lazy Dog 1234";
    int k;
    for (k = -60; k <= 60; k += 7) {
        caesar(strcpy(buf, s), k);
        caesar(buf, -k);
        CHECK_MSG(strcmp(buf, s) == 0, "shift %d then %d did not round-trip: %s", k, -k, buf);
    }
}
static void t_counts_case(void)
{
    int *c = counts_of("AaZz Mm");
    CHECK_INT(c[0], 2);
    CHECK_INT(c[25], 2);
    CHECK_INT(c[12], 2);
}
static void t_counts_reset(void)
{
    int *c = counts_of("");
    int i;
    for (i = 0; i < 26; i++) CHECK_MSG(c[i] == 0, "counts[%d] is %d for an empty string", i, c[i]);
    CHECK(guards_ok());
}
static void t_counts_high(void)
{
    int *c = counts_of("na\xc3\xafve \xff\x80\xe1\xfa");
    CHECK_MSG(guards_ok(), "wrote outside counts[0..25] (a byte >= 0x80 used as an index?)");
    CHECK_INT(c[0], 1);
    CHECK_INT(c[13], 1);
    CHECK_INT(c[21], 1);
    CHECK_INT(c[4], 1);
}

TESTS {
    VISIBLE("Hello, World! by 3", t_hello),
    VISIBLE("wrapping past z", t_wrap),
    VISIBLE("letter_counts example", t_counts),
    HIDDEN("negative shifts", t_negative),
    HIDDEN("shifts of 26 and more", t_big),
    HIDDEN("INT_MAX and INT_MIN shifts", t_extreme),
    HIDDEN("non-letters untouched", t_untouched),
    HIDDEN("UTF-8 and other high bytes", t_high_bytes),
    HIDDEN("shift there and back", t_round_trip),
    HIDDEN("counting is case-insensitive", t_counts_case),
    HIDDEN("every count is set", t_counts_reset),
    HIDDEN("counting with high bytes", t_counts_high),
} END_TESTS
