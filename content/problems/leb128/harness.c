#include "test.h"

size_t uleb128_encode(uint64_t value, uint8_t out[10]);
size_t sleb128_encode(int64_t value, uint8_t out[10]);
size_t uleb128_decode(const uint8_t *in, size_t len, uint64_t *value);
size_t sleb128_decode(const uint8_t *in, size_t len, int64_t *value);

#define I64_MIN (-INT64_MAX - 1)
#define CANARY 0xa5
static uint8_t buf[32];

static void hex(char *dst, const uint8_t *p, size_t n)
{
    static const char h[] = "0123456789abcdef";
    size_t i;
    for (i = 0; i < n && i < 16; i++) {
        *dst++ = h[p[i] >> 4];
        *dst++ = h[p[i] & 15];
        *dst++ = ' ';
    }
    *dst = 0;
}

/* Encodes into a canary-filled buffer and compares with the expected bytes. */
static int enc_u(uint64_t v, const uint8_t *want, size_t wn, int line)
{
    char g[64], w[64];
    size_t n, i;
    memset(buf, CANARY, sizeof buf);
    n = uleb128_encode(v, buf);
    hex(g, buf, n > 16 ? 16 : n);
    hex(w, want, wn);
    if (n != wn || memcmp(buf, want, wn) != 0) {
        codele_fail(line, "uleb128_encode(%llu): got [%s] (len %zu), want [%s] (len %zu)",
                    (unsigned long long)v, g, n, w, wn);
        return 0;
    }
    for (i = n; i < sizeof buf; i++)
        if (buf[i] != CANARY) { codele_fail(line, "uleb128_encode(%llu) wrote past the %zu bytes it returned", (unsigned long long)v, n); return 0; }
    return 1;
}
static int enc_s(int64_t v, const uint8_t *want, size_t wn, int line)
{
    char g[64], w[64];
    size_t n, i;
    memset(buf, CANARY, sizeof buf);
    n = sleb128_encode(v, buf);
    hex(g, buf, n > 16 ? 16 : n);
    hex(w, want, wn);
    if (n != wn || memcmp(buf, want, wn) != 0) {
        codele_fail(line, "sleb128_encode(%lld): got [%s] (len %zu), want [%s] (len %zu)",
                    (long long)v, g, n, w, wn);
        return 0;
    }
    for (i = n; i < sizeof buf; i++)
        if (buf[i] != CANARY) { codele_fail(line, "sleb128_encode(%lld) wrote past the %zu bytes it returned", (long long)v, n); return 0; }
    return 1;
}
#define ENC_U(v, ...) do { static const uint8_t w_[] = { __VA_ARGS__ }; if (!enc_u(v, w_, sizeof w_, __LINE__)) return; } while (0)
#define ENC_S(v, ...) do { static const uint8_t w_[] = { __VA_ARGS__ }; if (!enc_s(v, w_, sizeof w_, __LINE__)) return; } while (0)

static int dec_u(const uint8_t *in, size_t len, size_t want_n, uint64_t want, int line)
{
    char h[64];
    uint64_t v = 0x1234;
    size_t n = uleb128_decode(in, len, &v);
    hex(h, in, len);
    if (n != want_n) { codele_fail(line, "uleb128_decode([%s], %zu) returned %zu, want %zu", h, len, n, want_n); return 0; }
    if (n && v != want) { codele_fail(line, "uleb128_decode([%s]): value %llu, want %llu", h, (unsigned long long)v, (unsigned long long)want); return 0; }
    return 1;
}
static int dec_s(const uint8_t *in, size_t len, size_t want_n, int64_t want, int line)
{
    char h[64];
    int64_t v = 0x1234;
    size_t n = sleb128_decode(in, len, &v);
    hex(h, in, len);
    if (n != want_n) { codele_fail(line, "sleb128_decode([%s], %zu) returned %zu, want %zu", h, len, n, want_n); return 0; }
    if (n && v != want) { codele_fail(line, "sleb128_decode([%s]): value %lld, want %lld", h, (long long)v, (long long)want); return 0; }
    return 1;
}
#define DEC_U(n, v, ...) do { static const uint8_t i_[] = { __VA_ARGS__ }; if (!dec_u(i_, sizeof i_, n, v, __LINE__)) return; } while (0)
#define DEC_S(n, v, ...) do { static const uint8_t i_[] = { __VA_ARGS__ }; if (!dec_s(i_, sizeof i_, n, v, __LINE__)) return; } while (0)

static void t_uenc(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    ENC_U(0, 0x00);
    ENC_U(2, 0x02);
    ENC_U(127, 0x7f);
    ENC_U(128, 0x80, 0x01);
    ENC_U(129, 0x81, 0x01);
    ENC_U(12857, 0xb9, 0x64);
    ENC_U(624485, 0xe5, 0x8e, 0x26);
}
static void t_senc(void)
{
    ENC_S(0, 0x00);
    ENC_S(2, 0x02);
    ENC_S(-1, 0x7f);
    ENC_S(-2, 0x7e);
    ENC_S(127, 0xff, 0x00);
    ENC_S(-127, 0x81, 0x7f);
    ENC_S(128, 0x80, 0x01);
    ENC_S(-128, 0x80, 0x7f);
    ENC_S(-123456, 0xc0, 0xbb, 0x78);
}
static void t_dec_basic(void)
{
    DEC_U(3, 624485, 0xe5, 0x8e, 0x26, 0xff);
    DEC_S(2, -128, 0x80, 0x7f);
    DEC_U(0, 0, 0x80, 0x80);
}
static void t_sign_bit6(void)
{
    /* 63 and 64 straddle bit 6 of the first group. */
    ENC_S(63, 0x3f);
    ENC_S(64, 0xc0, 0x00);
    ENC_S(-64, 0x40);
    ENC_S(-65, 0xbf, 0x7f);
}
static void t_u_extremes(void)
{
    ENC_U(UINT64_MAX, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01);
    ENC_U((uint64_t)1 << 63, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01);
    ENC_U(((uint64_t)1 << 63) - 1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f);
    DEC_U(10, UINT64_MAX, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01);
}
static void t_s_extremes(void)
{
    ENC_S(INT64_MAX, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00);
    ENC_S(I64_MIN, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7f);
    DEC_S(10, INT64_MAX, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00);
    DEC_S(10, I64_MIN, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7f);
}
static void t_sign_extend(void)
{
    DEC_S(1, -1, 0x7f);
    DEC_S(1, -64, 0x40);
    DEC_S(1, 63, 0x3f);
    DEC_S(2, -65, 0xbf, 0x7f);
    DEC_S(3, -123456, 0xc0, 0xbb, 0x78);
    DEC_S(9, -((int64_t)1 << 62), 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x40);
}
static void t_padding(void)
{
    DEC_U(2, 0, 0x80, 0x00);
    DEC_U(4, 1, 0x81, 0x80, 0x80, 0x00);
    DEC_S(2, -1, 0xff, 0x7f);
    DEC_S(3, 5, 0x85, 0x80, 0x00);
    DEC_U(10, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00);
    DEC_S(10, -1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f);
}
static void t_trailing(void)
{
    DEC_U(1, 5, 0x05, 0x80, 0x80);
    DEC_S(1, -3, 0x7d, 0x01);
}
static void t_truncated(void)
{
    static const uint8_t one[] = { 0x05 };
    uint64_t u;
    int64_t s;
    CHECK_INT(uleb128_decode(one, 0, &u), 0);
    CHECK_INT(sleb128_decode(one, 0, &s), 0);
    DEC_U(0, 0, 0x80);
    DEC_S(0, 0, 0xff, 0xff);
    /* the terminator exists, but beyond len */
    {
        static const uint8_t t[] = { 0x80, 0x80, 0x01 };
        CHECK_INT(uleb128_decode(t, 2, &u), 0);
        CHECK_INT(sleb128_decode(t, 2, &s), 0);
    }
}
static void t_too_long(void)
{
    DEC_U(0, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00);
    DEC_S(0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f);
}
static void t_too_big_u(void)
{
    DEC_U(0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02);
    DEC_U(0, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7f);
    DEC_U(0, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x40);
}
static void t_too_big_s(void)
{
    /* the 10th byte's high bits disagree with bit 63 */
    DEC_S(0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01);
    DEC_S(0, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7e);
    DEC_S(0, 0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x40);
}
static uint64_t rng = 0x853c49e6748fea9bull;
static uint64_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return rng;
}
static void t_roundtrip(void)
{
    int i;
    for (i = 0; i < 3000; i++) {
        uint64_t u = next() >> (i % 64), du = 0;
        int64_t s = (int64_t)(next() >> (i % 64)), ds = 0;
        uint8_t b[10];
        size_t n, m;
        if (i & 1) s = -s - 1;
        n = uleb128_encode(u, b);
        m = uleb128_decode(b, n, &du);
        CHECK_MSG(m == n && du == u, "uleb128 round trip of %llu failed (len %zu, decoded %zu bytes, value %llu)",
                  (unsigned long long)u, n, m, (unsigned long long)du);
        n = sleb128_encode(s, b);
        m = sleb128_decode(b, n, &ds);
        CHECK_MSG(m == n && ds == s, "sleb128 round trip of %lld failed (len %zu, decoded %zu bytes, value %lld)",
                  (long long)s, n, m, (long long)ds);
    }
}
static void t_lengths(void)
{
    /* minimal length: 1 byte per 7 bits (unsigned), per 7 bits incl. sign (signed) */
    int k;
    uint8_t b[10];
    for (k = 0; k < 64; k++) {
        uint64_t u = (uint64_t)1 << k;
        int64_t s = k < 63 ? (int64_t)((uint64_t)1 << k) : INT64_MAX;
        size_t wu = (size_t)(k / 7 + 1), ws = (size_t)((k + 1) / 7 + 1);
        CHECK_MSG(uleb128_encode(u, b) == wu, "uleb128_encode(2^%d) should take %zu bytes", k, wu);
        if (k < 63)
            CHECK_MSG(sleb128_encode(s, b) == ws, "sleb128_encode(2^%d) should take %zu bytes", k, ws);
        CHECK_MSG(sleb128_encode(-s - 1 + (k < 63), b) == (k < 63 ? (size_t)(k / 7 + 1) : 10),
                  "sleb128_encode(-2^%d) has the wrong length", k);
    }
}

TESTS {
    VISIBLE("unsigned encode examples", t_uenc),
    VISIBLE("signed encode examples", t_senc),
    VISIBLE("decode examples", t_dec_basic),
    HIDDEN("signed values around bit 6 (63, 64, -64, -65)", t_sign_bit6),
    HIDDEN("unsigned 10-byte extremes", t_u_extremes),
    HIDDEN("INT64_MAX and INT64_MIN", t_s_extremes),
    HIDDEN("signed decode sign-extends short encodings", t_sign_extend),
    HIDDEN("non-minimal padding is accepted", t_padding),
    HIDDEN("bytes after the terminator are ignored", t_trailing),
    HIDDEN("truncated input, including len 0", t_truncated),
    HIDDEN("more than 10 bytes is rejected", t_too_long),
    HIDDEN("unsigned 10th byte overflowing 64 bits", t_too_big_u),
    HIDDEN("signed 10th byte not a sign extension of bit 63", t_too_big_s),
    HIDDEN("encodings are minimal for every power of two", t_lengths),
    HIDDEN("3000 random round trips", t_roundtrip),
} END_TESTS
