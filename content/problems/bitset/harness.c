#include "test.h"
#include "problem.h"

#define GUARD 0xdeadbeefcafef00dull
#define MAXW 40
static uint64_t region[MAXW + 2];
static uint64_t *const w = region + 1;

static void setup(Bitset *b, size_t nbits)
{
    size_t i;
    for (i = 0; i < MAXW + 2; i++) region[i] = GUARD;
    bitset_init(b, w, nbits);
}

static int guards_ok(size_t nbits)
{
    size_t i, n = nbits / 64 + (nbits % 64 != 0);
    if (region[0] != GUARD) return 0;
    for (i = n; i < MAXW + 1; i++) if (w[i] != GUARD) return 0;
    return 1;
}

static int padding_ok(size_t nbits)
{
    if (nbits % 64 == 0) return 1;
    return (w[nbits / 64] >> (nbits % 64)) == 0;
}

static void t_example(void)
{
    Bitset b;
    (void)codele_quote;
    setup(&b, 70);
    CHECK_UINT(bitset_words(70), 2);
    CHECK_UINT(w[0], 0);
    CHECK_UINT(w[1], 0);
    bitset_set(&b, 3); bitset_set(&b, 64); bitset_set(&b, 69);
    CHECK_UINT(w[0], 0x8);
    CHECK_UINT(w[1], 0x21);
    CHECK_UINT(bitset_count(&b), 3);
    CHECK_UINT(bitset_next_set(&b, 0), 3);
    CHECK_UINT(bitset_next_set(&b, 4), 64);
    CHECK_UINT(bitset_next_set(&b, 70), 70);
    bitset_set(&b, 70);
    CHECK_UINT(w[1], 0x21);
    bitset_set_all(&b);
    CHECK_UINT(w[1], 0x3f);
    CHECK(guards_ok(70));
}

static void t_set_clear(void)
{
    Bitset b;
    setup(&b, 10);
    bitset_set(&b, 0);
    bitset_set(&b, 9);
    CHECK(bitset_test(&b, 0));
    CHECK(bitset_test(&b, 9));
    CHECK(!bitset_test(&b, 5));
    bitset_clear(&b, 0);
    CHECK(!bitset_test(&b, 0));
    CHECK_UINT(w[0], 0x200);
    CHECK(guards_ok(10));
}

static void t_words(void)
{
    CHECK_UINT(bitset_words(0), 0);
    CHECK_UINT(bitset_words(1), 1);
    CHECK_UINT(bitset_words(64), 1);
    CHECK_UINT(bitset_words(65), 2);
    CHECK_UINT(bitset_words(128), 2);
}

static void t_words_max(void)
{
    CHECK_UINT(bitset_words(SIZE_MAX), SIZE_MAX / 64 + 1);
    CHECK_UINT(bitset_words(SIZE_MAX - 62), SIZE_MAX / 64 + 1);
    CHECK_UINT(bitset_words(SIZE_MAX - 63), SIZE_MAX / 64);
}

static void t_layout(void)
{
    Bitset b;
    setup(&b, 256);
    bitset_set(&b, 0); bitset_set(&b, 63); bitset_set(&b, 64);
    bitset_set(&b, 127); bitset_set(&b, 200);
    CHECK_UINT(w[0], 0x8000000000000001ull);
    CHECK_UINT(w[1], 0x8000000000000001ull);
    CHECK_UINT(w[2], 0);
    CHECK_UINT(w[3], ((uint64_t)1) << 8);
    CHECK(guards_ok(256));
}

static void t_high_half(void)
{
    Bitset b;
    size_t i;
    setup(&b, 128);
    for (i = 32; i < 64; i++) bitset_set(&b, i);
    CHECK_MSG(w[0] == 0xffffffff00000000ull, "bits 32..63 should set the high half of word 0");
    CHECK_UINT(bitset_count(&b), 32);
    CHECK(!bitset_test(&b, 0));
    CHECK(bitset_test(&b, 40));
    CHECK_UINT(bitset_next_set(&b, 0), 32);
    bitset_clear(&b, 40);
    CHECK_UINT(w[0], 0xfffffeff00000000ull);
    bitset_set(&b, 100);
    CHECK_UINT(w[1], ((uint64_t)1) << 36);
}

static void t_out_of_range(void)
{
    Bitset b;
    setup(&b, 70);
    bitset_set(&b, 70);
    bitset_set(&b, 127);
    bitset_set(&b, 128);
    bitset_set(&b, SIZE_MAX);
    CHECK_MSG(w[1] == 0, "set past nbits wrote padding bits");
    CHECK(guards_ok(70));
    CHECK(!bitset_test(&b, 70));
    CHECK(!bitset_test(&b, SIZE_MAX));
    w[1] = 0;
    bitset_set(&b, 69);
    bitset_clear(&b, 133);
    bitset_clear(&b, SIZE_MAX);
    CHECK(bitset_test(&b, 69));
    CHECK(guards_ok(70));
}

static void t_set_all_partial(void)
{
    Bitset b;
    setup(&b, 130);
    bitset_set_all(&b);
    CHECK_UINT(w[0], UINT64_MAX);
    CHECK_UINT(w[1], UINT64_MAX);
    CHECK_MSG(padding_ok(130), "set_all set padding bits: w[2] = 0x%llx", (unsigned long long)w[2]);
    CHECK_UINT(w[2], 3);
    CHECK_UINT(bitset_count(&b), 130);
    CHECK_UINT(bitset_next_set(&b, 129), 129);
    CHECK(guards_ok(130));
}

static void t_set_all_exact(void)
{
    Bitset b;
    setup(&b, 192);
    bitset_set_all(&b);
    CHECK_UINT(w[2], UINT64_MAX);
    CHECK_UINT(bitset_count(&b), 192);
    CHECK(guards_ok(192));
    setup(&b, 1);
    bitset_set_all(&b);
    CHECK_UINT(w[0], 1);
    CHECK(guards_ok(1));
}

static void t_next_beyond(void)
{
    Bitset b;
    setup(&b, 100);
    bitset_set(&b, 99);
    CHECK_UINT(bitset_next_set(&b, 99), 99);
    CHECK_UINT(bitset_next_set(&b, 100), 100);
    CHECK_UINT(bitset_next_set(&b, 101), 100);
    CHECK_UINT(bitset_next_set(&b, 5000), 100);
    CHECK_UINT(bitset_next_set(&b, SIZE_MAX), 100);
    bitset_clear(&b, 99);
    CHECK_UINT(bitset_next_set(&b, 0), 100);
    CHECK_UINT(bitset_next_set(&b, 64), 100);
}

static void t_next_mid_word(void)
{
    Bitset b;
    setup(&b, 64 * 5);
    bitset_set(&b, 10); bitset_set(&b, 11); bitset_set(&b, 300);
    CHECK_UINT(bitset_next_set(&b, 10), 10);
    CHECK_UINT(bitset_next_set(&b, 11), 11);
    CHECK_UINT(bitset_next_set(&b, 12), 300);
    CHECK_UINT(bitset_next_set(&b, 63), 300);
    CHECK_UINT(bitset_next_set(&b, 301), 320);
}

static void t_zero_bits(void)
{
    Bitset b;
    bitset_init(&b, NULL, 0);
    CHECK_UINT(bitset_count(&b), 0);
    CHECK_UINT(bitset_next_set(&b, 0), 0);
    CHECK(!bitset_test(&b, 0));
    bitset_set(&b, 0);
    bitset_set_all(&b);
    bitset_clear(&b, 0);
    CHECK_UINT(bitset_count(&b), 0);
}

static void t_random(void)
{
    static bool model[2000];
    const size_t nbits = 1999;
    Bitset b;
    uint32_t s = 4242;
    size_t i, step, cnt = 0;
    setup(&b, nbits);
    for (step = 0; step < 6000; step++) {
        s = s * 1664525u + 1013904223u;
        i = (s >> 8) % 2100;
        if ((s >> 4) & 1) {
            bitset_set(&b, i);
            if (i < nbits) model[i] = true;
        } else {
            bitset_clear(&b, i);
            if (i < nbits) model[i] = false;
        }
    }
    for (i = 0; i < nbits; i++) {
        CHECK_MSG(bitset_test(&b, i) == model[i], "bit %u wrong", (unsigned)i);
        cnt += model[i];
    }
    CHECK_UINT(bitset_count(&b), cnt);
    {
        size_t j = bitset_next_set(&b, 0), k;
        for (k = 0; k < nbits; k++) {
            if (model[k]) {
                CHECK_MSG(j == k, "next_set walk: got %u, want %u", (unsigned)j, (unsigned)k);
                j = bitset_next_set(&b, k + 1);
            }
        }
        CHECK_UINT(j, nbits);
    }
    CHECK(padding_ok(nbits));
    CHECK(guards_ok(nbits));
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("set, test and clear", t_set_clear),
    VISIBLE("words needed", t_words),
    HIDDEN("bitset_words(SIZE_MAX) does not overflow", t_words_max),
    HIDDEN("bit i lives in word i/64 at bit i%64", t_layout),
    HIDDEN("bits 32..63 of a word", t_high_half),
    HIDDEN("out-of-range indices are ignored", t_out_of_range),
    HIDDEN("set_all leaves padding bits zero", t_set_all_partial),
    HIDDEN("set_all with nbits a multiple of 64, and nbits = 1", t_set_all_exact),
    HIDDEN("next_set from at or beyond the end", t_next_beyond),
    HIDDEN("next_set starting mid-word", t_next_mid_word),
    HIDDEN("zero-bit set", t_zero_bits),
    HIDDEN("random set/clear against a model", t_random),
} END_TESTS
