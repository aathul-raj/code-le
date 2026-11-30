#include "test.h"

size_t b64_encode(const unsigned char *src, size_t n, char *dst);
ptrdiff_t b64_decode(const char *src, size_t len, unsigned char *dst);

#define CANARY 0xa5
static unsigned char out[4096];

static int canary_ok(size_t from)
{
    size_t i;
    for (i = from; i < sizeof out; i++)
        if (out[i] != CANARY) return 0;
    return 1;
}

static void enc_is(const char *in, size_t n, const char *want)
{
    size_t r;
    memset(out, CANARY, sizeof out);
    r = b64_encode((const unsigned char *)in, n, (char *)out);
    CHECK_STR((char *)out, want);
    CHECK_UINT(r, strlen(want));
    CHECK_MSG(canary_ok(strlen(want) + 1), "wrote past the end of the encoded string");
}
#define ENC(lit, want) do { enc_is(lit, sizeof(lit) - 1, want); if (codele_failed) return; } while (0)

static void dec_is(const char *in, const char *want, size_t wn)
{
    ptrdiff_t r;
    size_t len = strlen(in);
    memset(out, CANARY, sizeof out);
    r = b64_decode(in, len, out);
    CHECK_INT(r, (ptrdiff_t)wn);
    CHECK_MEM(out, want, wn);
    CHECK_MSG(canary_ok(len / 4 * 3), "wrote past len/4*3 bytes");
}
#define DEC(in, lit) do { dec_is(in, lit, sizeof(lit) - 1); if (codele_failed) return; } while (0)

static void rejects(const char *in, size_t len)
{
    memset(out, CANARY, sizeof out);
    CHECK_MSG(b64_decode(in, len, out) == -1, "accepted invalid input of length %zu", len);
    CHECK_MSG(canary_ok(len / 4 * 3), "wrote past len/4*3 bytes while failing");
}
#define BAD(lit) do { rejects(lit, sizeof(lit) - 1); if (codele_failed) return; } while (0)

static void t_enc(void) { ENC("Man", "TWFu"); ENC("Ma", "TWE="); ENC("M", "TQ=="); ENC("", ""); }
static void t_dec(void) { DEC("TWFu", "Man"); DEC("TQ==", "M"); DEC("TWE=", "Ma"); DEC("", ""); }
static void t_bad_len(void) { BAD("TQ"); BAD("TWFuT"); }
static void t_pad_bits(void) { BAD("TR=="); BAD("TWF="); BAD("QQ=A"); }
static void t_rfc_vectors(void)
{
    ENC("f", "Zg=="); ENC("fo", "Zm8="); ENC("foo", "Zm9v");
    ENC("foob", "Zm9vYg=="); ENC("fooba", "Zm9vYmE="); ENC("foobar", "Zm9vYmFy");
    DEC("Zg==", "f"); DEC("Zm8=", "fo"); DEC("Zm9v", "foo");
    DEC("Zm9vYg==", "foob"); DEC("Zm9vYmE=", "fooba"); DEC("Zm9vYmFy", "foobar");
}
static void t_high_bytes(void)
{
    ENC("\xff\xff\xff", "////"); ENC("\xfb\xff", "+/8="); ENC("\0\0\0", "AAAA"); ENC("\0", "AA==");
    DEC("////", "\xff\xff\xff"); DEC("+/8=", "\xfb\xff"); DEC("AAAA", "\0\0\0");
}
static void t_mid_pad(void) { BAD("TQ==TQ=="); BAD("TW=uTWFu"); BAD("TWFu=WFu"); }
static void t_too_much_pad(void) { BAD("T==="); BAD("===="); BAD("TWFu===="); BAD("=QQQ"); }
static void t_bad_chars(void)
{
    BAD("TWF\n"); BAD("TW u"); BAD("TWF-"); BAD("TWF_"); BAD("TWF\x80"); BAD("TWF\xc1"); BAD("TWF.");
}
static void t_nul_char(void)
{
    /* Input is length-delimited: an embedded NUL is just an invalid character. */
    rejects("TW\0u", 4);
}
static void t_not_nul_terminated(void)
{
    /* Only len characters count; what follows must be ignored. */
    static const char s[] = "TWFuXXXX";
    memset(out, CANARY, sizeof out);
    CHECK_INT(b64_decode(s, 4, out), 3);
    CHECK_MEM(out, "Man", 3);
}

static uint32_t rng = 777;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static void t_roundtrip(void)
{
    static unsigned char in[600];
    static char txt[1000];
    size_t n, i, e;
    for (n = 0; n < 600; n += 1 + n / 7) {
        for (i = 0; i < n; i++) in[i] = (unsigned char)rnd();
        e = b64_encode(in, n, txt);
        CHECK_UINT(e, 4 * ((n + 2) / 3));
        CHECK_UINT(strlen(txt), e);
        memset(out, CANARY, sizeof out);
        CHECK_INT(b64_decode(txt, e, out), (ptrdiff_t)n);
        CHECK_MEM(out, in, n);
    }
}

TESTS {
    VISIBLE("encode examples", t_enc),
    VISIBLE("decode examples", t_dec),
    VISIBLE("length not a multiple of 4", t_bad_len),
    VISIBLE("nonzero padding bits", t_pad_bits),
    HIDDEN("RFC 4648 test vectors", t_rfc_vectors),
    HIDDEN("bytes 0x00 and 0xff, '+' and '/'", t_high_bytes),
    HIDDEN("padding before the last group", t_mid_pad),
    HIDDEN("three or four padding characters", t_too_much_pad),
    HIDDEN("whitespace, URL-safe and high-bit characters", t_bad_chars),
    HIDDEN("embedded NUL character", t_nul_char),
    HIDDEN("only len characters are read", t_not_nul_terminated),
    HIDDEN("random round trips, lengths 0..599", t_roundtrip),
} END_TESTS
