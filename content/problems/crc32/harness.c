#include "test.h"

uint32_t crc32_update(uint32_t crc, const void *buf, size_t len);

/* Expected values below come from Python's zlib.crc32. */
#define EQ(expr, want) CHECK_MSG((expr) == (uint32_t)(want), "%s: got 0x%08x, want 0x%08x", #expr, (unsigned)(expr), (unsigned)(want))

static unsigned char big[1 << 18];
static void fill_big(void)
{
    uint32_t x = 0x12345678u;
    size_t i;
    for (i = 0; i < sizeof big; i++) {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        big[i] = (unsigned char)(x >> 24);
    }
}

static void t_check(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    EQ(crc32_update(0, "123456789", 9), 0xcbf43926u);
}
static void t_short(void)
{
    EQ(crc32_update(0, "a", 1), 0xe8b7be43u);
    EQ(crc32_update(0, "The quick brown fox jumps over the lazy dog", 43), 0x414fa339u);
}
static void t_chain_example(void)
{
    EQ(crc32_update(crc32_update(0, "1234", 4), "56789", 5), 0xcbf43926u);
}
static void t_empty(void)
{
    EQ(crc32_update(0, "", 0), 0);
    EQ(crc32_update(0, NULL, 0), 0);
    EQ(crc32_update(0xcbf43926u, NULL, 0), 0xcbf43926u);
    EQ(crc32_update(0xdeadbeefu, "", 0), 0xdeadbeefu);
}
static void t_zeros(void)
{
    static const unsigned char z[32];
    EQ(crc32_update(0, z, 1), 0xd202ef8du);
    EQ(crc32_update(0, z, 32), 0x190a55adu);
}
static void t_high(void)
{
    static const unsigned char ff[32] = {
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff };
    static const unsigned char b80[1] = { 0x80 };
    EQ(crc32_update(0, b80, 1), 0x3fba6cadu);
    EQ(crc32_update(0, ff, 32), 0xff6cab0bu);
}
static void t_all_bytes(void)
{
    unsigned char b[256];
    int i;
    for (i = 0; i < 256; i++) b[i] = (unsigned char)i;
    EQ(crc32_update(0, b, 256), 0x29058c73u);
}
static void t_byte_at_a_time(void)
{
    const char *s = "123456789";
    uint32_t c = 0;
    int i;
    for (i = 0; i < 9; i++) c = crc32_update(c, s + i, 1);
    EQ(c, 0xcbf43926u);
}
static void t_empty_chunks(void)
{
    uint32_t c = crc32_update(0, NULL, 0);
    c = crc32_update(c, "12345", 5);
    c = crc32_update(c, NULL, 0);
    c = crc32_update(c, "6789", 4);
    c = crc32_update(c, "", 0);
    EQ(c, 0xcbf43926u);
}
static void t_big(void)
{
    fill_big();
    EQ(crc32_update(0, big, 1000), 0xa46ef47au);
    EQ(crc32_update(0, big, sizeof big), 0x6114c273u);
}
static void t_random_splits(void)
{
    uint32_t r = 0x9e3779b9u;
    int k;
    fill_big();
    for (k = 0; k < 20; k++) {
        size_t off = 0, n;
        uint32_t c = 0;
        while (off < sizeof big) {
            r ^= r << 13; r ^= r >> 17; r ^= r << 5;
            n = r % 5000;
            if (n > sizeof big - off) n = sizeof big - off;
            c = crc32_update(c, big + off, n);
            off += n;
        }
        CHECK_MSG(c == 0x6114c273u, "split #%d into random chunks: got 0x%08x, want 0x6114c273", k, (unsigned)c);
    }
}

TESTS {
    VISIBLE("check value of \"123456789\"", t_check),
    VISIBLE("\"a\" and the quick brown fox", t_short),
    VISIBLE("two chunks equal one shot", t_chain_example),
    HIDDEN("empty input returns crc unchanged", t_empty),
    HIDDEN("zero bytes", t_zeros),
    HIDDEN("bytes 0x80 and 0xff", t_high),
    HIDDEN("all 256 byte values", t_all_bytes),
    HIDDEN("one byte per call", t_byte_at_a_time),
    HIDDEN("empty chunks in the middle of a chain", t_empty_chunks),
    HIDDEN("256 KiB of pseudo-random data", t_big),
    HIDDEN("256 KiB in random-sized chunks", t_random_splits),
} END_TESTS
