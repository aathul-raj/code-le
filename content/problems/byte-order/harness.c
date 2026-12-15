#include "test.h"
#include "problem.h"

/* Buffers start at odd offsets so nothing can rely on alignment. */
static uint8_t raw[64];
static uint8_t *at(const uint8_t *bytes, size_t n)
{
    memset(raw, 0xee, sizeof raw);
    memcpy(raw + 3, bytes, n);
    return raw + 3;
}
static int untouched(size_t from, size_t to)
{
    size_t i;
    for (i = from; i < to; i++) if (raw[i] != 0xee) return 0;
    return 1;
}

static void t_loads(void)
{
    static const uint8_t a[] = {0x34, 0x12}, b[] = {0x12, 0x34, 0x56, 0x78};
    CHECK_UINT(load_le16(at(a, 2)), 0x1234);
    CHECK_UINT(load_be32(at(b, 4)), 0x12345678);
}
static void t_stores(void)
{
    static const uint8_t w[] = {0xde, 0xad, 0xbe, 0xef};
    uint8_t *p = at(w, 0);
    store_be32(p, 0xdeadbeefu);
    CHECK_MEM(p, w, 4);
}
static void t_header(void)
{
    static const uint8_t h[] = {0x43, 0x4c, 0x45, 0x31, 0x02, 0x00, 0x01, 0x80,
                                0xff, 0xff, 0xff, 0x9c, 0x00, 0x10, 0x00, 0x00};
    struct hdr out;
    CHECK_INT(parse_hdr(at(h, 16), 16, &out), 16);
    CHECK_UINT(out.version, 2);
    CHECK_UINT(out.flags, 0x8001);
    CHECK_INT(out.delta, -100);
    CHECK_UINT(out.length, 4096);
}
static void t_high_bytes(void)
{
    static const uint8_t a[] = {0xff, 0xfe}, b[] = {0xfe, 0xdc, 0xba, 0x98};
    CHECK_UINT(load_le16(at(a, 2)), 0xfeff);
    CHECK_UINT(load_be32(at(b, 4)), 0xfedcba98u);
}
static void t_le64(void)
{
    static const uint8_t a[] = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
    static const uint8_t b[] = {0xef, 0xcd, 0xab, 0x89, 0x67, 0x45, 0x23, 0xf1};
    static const uint8_t c[] = {0, 0, 0, 0, 0, 0, 0, 0x80};
    CHECK_UINT(load_le64(at(a, 8)), 0x0102030405060708ULL);
    CHECK_UINT(load_le64(at(b, 8)), 0xf123456789abcdefULL);
    CHECK_UINT(load_le64(at(c, 8)), 0x8000000000000000ULL);
}
static void t_signed(void)
{
    static const uint8_t a[] = {0xff, 0xff, 0xff, 0xfe}, b[] = {0x80, 0, 0, 0}, c[] = {0x7f, 0xff, 0xff, 0xff};
    static const uint8_t d[] = {0, 0, 0, 0};
    CHECK_INT(load_be32s(at(a, 4)), -2);
    CHECK_INT(load_be32s(at(b, 4)), -2147483647 - 1);
    CHECK_INT(load_be32s(at(c, 4)), 2147483647);
    CHECK_INT(load_be32s(at(d, 4)), 0);
}
static void t_store_exact(void)
{
    static const uint8_t w[] = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
    uint8_t *p = at(w, 0);
    store_le64(p, 0x0102030405060708ULL);
    CHECK_MEM(p, w, 8);
    CHECK_MSG(untouched(0, 3) && untouched(11, sizeof raw), "store_le64 wrote outside its 8 bytes");
    p = at(w, 0);
    store_be32(p, 0x01020304u);
    CHECK_MSG(untouched(0, 3) && untouched(7, sizeof raw), "store_be32 wrote outside its 4 bytes");
}
static void t_round_trip(void)
{
    uint8_t *p = at((const uint8_t *)"", 0);
    uint64_t v = 0x9e3779b97f4a7c15ULL;
    int i;
    for (i = 0; i < 40; i++) {
        uint32_t s = (uint32_t)(v >> 13);
        store_le64(p, v);
        CHECK_MSG(load_le64(p) == v, "le64 round trip failed for 0x%llx", (unsigned long long)v);
        store_be32(p, s);
        CHECK_MSG(load_be32(p) == s, "be32 round trip failed for 0x%x", (unsigned)s);
        v = v * 6364136223846793005ULL + 1442695040888963407ULL;
    }
}
static void t_hdr_short(void)
{
    static const uint8_t h[] = {0x43, 0x4c, 0x45, 0x31, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0};
    struct hdr out = {7, 7, 7, 7};
    CHECK_INT(parse_hdr(at(h, 16), 15, &out), 0);
    CHECK_MSG(out.version == 7 && out.flags == 7 && out.delta == 7 && out.length == 7, "*out changed on failure");
    CHECK_INT(parse_hdr(at(h, 16), 0, &out), 0);
}
static void t_hdr_magic(void)
{
    static const uint8_t h[] = {0x43, 0x4c, 0x45, 0x32, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0};
    static const uint8_t g[] = {0x31, 0x45, 0x4c, 0x43, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0};
    struct hdr out = {7, 7, 7, 7};
    CHECK_INT(parse_hdr(at(h, 16), 16, &out), 0);
    CHECK_INT(parse_hdr(at(g, 16), 16, &out), 0);
    CHECK_MSG(out.version == 7, "*out changed on failure");
}
static void t_hdr_longer(void)
{
    static const uint8_t h[] = {0x43, 0x4c, 0x45, 0x31, 0xff, 0xff, 0x00, 0x00,
                                0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xaa, 0xbb};
    struct hdr out;
    CHECK_INT(parse_hdr(at(h, 18), 18, &out), 16);
    CHECK_UINT(out.version, 0xffff);
    CHECK_UINT(out.flags, 0);
    CHECK_INT(out.delta, 2147483647);
    CHECK_UINT(out.length, 0xffffffffu);
}

TESTS {
    VISIBLE("load_le16 and load_be32", t_loads),
    VISIBLE("store_be32", t_stores),
    VISIBLE("parse_hdr example", t_header),
    HIDDEN("bytes with the top bit set", t_high_bytes),
    HIDDEN("load_le64 high bytes", t_le64),
    HIDDEN("signed big-endian extremes", t_signed),
    HIDDEN("stores write exactly their width", t_store_exact),
    HIDDEN("store then load round trips", t_round_trip),
    HIDDEN("header too short", t_hdr_short),
    HIDDEN("wrong magic", t_hdr_magic),
    HIDDEN("header with trailing bytes", t_hdr_longer),
} END_TESTS
