#include "test.h"

ptrdiff_t url_decode(char *s, int plus_is_space);

#define CANARY 0x5a
static char buf[256];

/* Decode a copy of in (placed at the start of buf, canaries after its NUL). */
static ptrdiff_t dec(const char *in, int plus)
{
    memset(buf, CANARY, sizeof buf);
    strcpy(buf, in);
    return url_decode(buf, plus);
}
static int canary_ok(const char *in)
{
    size_t i;
    for (i = strlen(in) + 1; i < sizeof buf; i++)
        if ((unsigned char)buf[i] != CANARY) return 0;
    return 1;
}
#define D(in, plus, want) do { ptrdiff_t r_ = dec(in, plus); CHECK_INT(r_, (ptrdiff_t)(sizeof(want) - 1)); \
    CHECK_MEM(buf, want, sizeof(want)); CHECK_MSG(canary_ok(in), "wrote past the original NUL"); } while (0)
#define BAD(in) do { CHECK_MSG(dec(in, 0) == -1, "accepted malformed \"%s\"", in); \
    CHECK_MSG(canary_ok(in), "wrote past the original NUL"); } while (0)

static void t_basic(void) { (void)codele_quote; /* silence -Wunused-function */ D("hello%20world", 0, "hello world"); }
static void t_plus(void) { D("a+b%2Bc", 1, "a b+c"); D("a+b%2Bc", 0, "a+b+c"); }
static void t_bad(void) { BAD("100%"); BAD("%G1"); }
static void t_case(void) { D("%e2%82%AC", 0, "\xe2\x82\xac"); D("%Ff%fF", 0, "\xff\xff"); }
static void t_single_pass(void) { D("%2541", 0, "%41"); D("%25%32%30", 0, "%20"); D("%2B+", 1, "+ "); }
static void t_truncated(void) { BAD("%4"); BAD("abc%"); BAD("%"); BAD("%4%41"); BAD("ok%%41"); }
static void t_non_hex(void) { BAD("%1G"); BAD("%g0"); BAD("% 1"); BAD("%-1"); BAD("%x1"); BAD("%\xe9" "1"); }
static void t_nul_byte(void) { D("a%00b", 0, "a\0b"); D("%00", 0, "\0"); }
static void t_empty_and_plain(void) { D("", 0, ""); D("", 1, ""); D("no escapes here", 1, "no escapes here"); }
static void t_high_bytes(void) { D("caf\xc3\xa9%21", 0, "caf\xc3\xa9!"); D("\xff+", 1, "\xff "); }
static void t_all_bytes(void)
{
    static const char hx[] = "0123456789ABCDEF";
    char in[3 * 255 + 1];
    int i;
    ptrdiff_t r;
    for (i = 1; i < 256; i++) {
        in[3 * (i - 1)] = '%';
        in[3 * (i - 1) + 1] = hx[i >> 4];
        in[3 * (i - 1) + 2] = hx[i & 15];
    }
    in[3 * 255] = '\0';
    {
        static char big[1024];
        memcpy(big, in, sizeof in);
        r = url_decode(big, 1);
        CHECK_INT(r, 255);
        for (i = 1; i < 256; i++)
            CHECK_MSG((unsigned char)big[i - 1] == i, "byte %d decoded as 0x%02x", i, (unsigned char)big[i - 1]);
        CHECK_INT(big[255], 0);
    }
}
static void t_mixed(void)
{
    D("q=a+%26+b&x=%3D%3d", 1, "q=a & b&x===");
    D("%7e%7E~", 0, "~~~");
}

TESTS {
    VISIBLE("%20 in the middle", t_basic),
    VISIBLE("plus with and without the flag", t_plus),
    VISIBLE("percent at end, non-hex digit", t_bad),
    HIDDEN("hex digits in either case", t_case),
    HIDDEN("decoded bytes are not decoded again", t_single_pass),
    HIDDEN("truncated escapes", t_truncated),
    HIDDEN("non-hex characters after %", t_non_hex),
    HIDDEN("%00 decodes to an embedded NUL", t_nul_byte),
    HIDDEN("empty and escape-free strings", t_empty_and_plain),
    HIDDEN("raw high bytes pass through", t_high_bytes),
    HIDDEN("every byte value 1..255", t_all_bytes),
    HIDDEN("query string", t_mixed),
} END_TESTS
