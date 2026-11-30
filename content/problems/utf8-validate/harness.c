#include "test.h"

ptrdiff_t utf8_count(const unsigned char *s, size_t n, size_t *err_off);

#define SENTINEL ((size_t)0xdeadbeef)

/* Copy the input into a heap block of exactly n bytes so reading s[n] is
   caught by ASan on the host. */
static ptrdiff_t run(const char *bytes, size_t n, size_t *off)
{
    unsigned char *p = malloc(n ? n : 1);
    ptrdiff_t r;
    memcpy(p, bytes, n);
    *off = SENTINEL;
    r = utf8_count(p, n, off);
    free(p);
    return r;
}

#define OK(str, want) do { size_t o_; \
    CHECK_INT(run(str, sizeof(str) - 1, &o_), want); \
    CHECK_MSG(o_ == SENTINEL, "err_off was modified on success"); } while (0)
#define BAD(str, off) do { size_t o_; \
    CHECK_INT(run(str, sizeof(str) - 1, &o_), -1); \
    CHECK_UINT(o_, off); } while (0)

static void t_examples(void)
{
    (void)codele_quote; /* test.h helper unused here; silence -Wunused-function */
    OK("h\xc3\xa9llo", 5);
    OK("\xe2\x82\xac", 1);
    OK("\xf0\x9d\x84\x9e", 1);
    OK("", 0);
}
static void t_stray(void)     { BAD("ab\x80", 2); BAD("\xbf", 0); }
static void t_overlong2(void) { BAD("a\xc0\xaf", 1); BAD("\xc1\xbf", 0); }
static void t_trunc_end(void) { BAD("x\xe2\x82", 1); }
static void t_ascii(void)     { OK("The quick brown fox jumps over the lazy dog", 43); }
static void t_nul(void)       { OK("a\0b\0", 4); }
static void t_boundaries(void)
{
    OK("\x7f", 1);                  /* U+007F */
    OK("\xc2\x80", 1);              /* U+0080 */
    OK("\xdf\xbf", 1);              /* U+07FF */
    OK("\xe0\xa0\x80", 1);          /* U+0800 */
    OK("\xef\xbf\xbf", 1);          /* U+FFFF */
    OK("\xf0\x90\x80\x80", 1);      /* U+10000 */
    OK("\xf4\x8f\xbf\xbf", 1);      /* U+10FFFF */
}
static void t_overlong3(void) { BAD("ok\xe0\x80\xaf", 2); BAD("\xe0\x9f\xbf", 0); }
static void t_overlong4(void) { BAD("\xf0\x8f\xbf\xbf", 0); BAD("z\xf0\x80\x80\xaf", 1); }
static void t_surrogates(void)
{
    BAD("\xed\xa0\x80", 0);         /* U+D800 */
    BAD("ab\xed\xbf\xbf", 2);       /* U+DFFF */
    OK("\xed\x9f\xbf", 1);          /* U+D7FF, just below */
    OK("\xee\x80\x80", 1);          /* U+E000, just above */
}
static void t_too_big(void)
{
    BAD("\xf4\x90\x80\x80", 0);     /* U+110000 */
    BAD("a\xf5\x80\x80\x80", 1);
    BAD("\xf8\x88\x80\x80\x80", 0);
    BAD("\xff", 0);
}
static void t_trunc_mid(void)
{
    BAD("\xe2\x82" "A", 0);         /* continuation replaced by ASCII */
    BAD("ab\xf0\x9d\x84" "c", 2);
    BAD("\xc3\xc3\xa9", 0);         /* lead byte where continuation expected */
}
static void t_trunc_4(void)   { BAD("\xf0\x9d\x84", 0); BAD("\xc3", 0); }
static void t_first_error(void)
{
    BAD("\xc3\xa9\xc3\xa9\x80\xff", 4);
}
static void t_null_off(void)
{
    unsigned char b[2] = { 0xc0, 0x80 };
    CHECK_INT(utf8_count(b, 2, NULL), -1);
    CHECK_INT(utf8_count(b, 0, NULL), 0);
}
static void t_len_limit(void)
{
    /* Only the first n bytes count: a valid prefix of a longer buffer. */
    unsigned char b[4] = { 'a', 0xe2, 0x82, 0xac };
    size_t o = SENTINEL;
    CHECK_INT(utf8_count(b, 1, &o), 1);
    CHECK_INT(utf8_count(b, 3, &o), -1);
    CHECK_UINT(o, 1);
}

static uint32_t rng = 12345;
static uint32_t rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 8; }

static size_t enc(uint32_t cp, unsigned char *o)
{
    if (cp < 0x80) { o[0] = (unsigned char)cp; return 1; }
    if (cp < 0x800) { o[0] = (unsigned char)(0xC0 | (cp >> 6)); o[1] = (unsigned char)(0x80 | (cp & 63)); return 2; }
    if (cp < 0x10000) {
        o[0] = (unsigned char)(0xE0 | (cp >> 12)); o[1] = (unsigned char)(0x80 | ((cp >> 6) & 63));
        o[2] = (unsigned char)(0x80 | (cp & 63)); return 3;
    }
    o[0] = (unsigned char)(0xF0 | (cp >> 18)); o[1] = (unsigned char)(0x80 | ((cp >> 12) & 63));
    o[2] = (unsigned char)(0x80 | ((cp >> 6) & 63)); o[3] = (unsigned char)(0x80 | (cp & 63)); return 4;
}

static void t_random(void)
{
    static unsigned char buf[40000];
    size_t n = 0, o = SENTINEL, last = 0, last_len = 1;
    int i, cps = 0;
    for (i = 0; i < 8000; i++) {
        uint32_t cp;
        switch (rnd() % 4) {
        case 0: cp = rnd() % 0x80; break;
        case 1: cp = 0x80 + rnd() % 0x780; break;
        case 2: do cp = 0x800 + rnd() % 0xF800; while (cp >= 0xD800 && cp <= 0xDFFF); break;
        default: cp = 0x10000 + rnd() % 0x100000; break;
        }
        if (i == 7999) cp = 0x1F600; /* end on a 4-byte character */
        last = n;
        last_len = enc(cp, buf + n);
        n += last_len;
        cps++;
    }
    CHECK_INT(utf8_count(buf, n, &o), cps);
    CHECK_UINT(last_len, 4);
    buf[n - 1] = 0x41;  /* last sequence now cut short by 'A' */
    CHECK_INT(utf8_count(buf, n, &o), -1);
    CHECK_UINT(o, last);
}

TESTS {
    VISIBLE("examples from the statement", t_examples),
    VISIBLE("stray continuation byte", t_stray),
    VISIBLE("overlong 2-byte encoding", t_overlong2),
    VISIBLE("truncated at end of input", t_trunc_end),
    HIDDEN("plain ASCII", t_ascii),
    HIDDEN("embedded NUL bytes are code points", t_nul),
    HIDDEN("first and last code point of each length", t_boundaries),
    HIDDEN("overlong 3-byte encoding", t_overlong3),
    HIDDEN("overlong 4-byte encoding", t_overlong4),
    HIDDEN("surrogates rejected, neighbours accepted", t_surrogates),
    HIDDEN("above U+10FFFF and never-valid bytes", t_too_big),
    HIDDEN("sequence cut short by another byte", t_trunc_mid),
    HIDDEN("lone lead bytes at end", t_trunc_4),
    HIDDEN("reports the first error", t_first_error),
    HIDDEN("err_off may be NULL", t_null_off),
    HIDDEN("never reads past n", t_len_limit),
    HIDDEN("8000 random code points", t_random),
} END_TESTS
