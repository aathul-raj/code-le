#include "test.h"
#include <stdbool.h>

bool is_pow2(uint32_t x);
uint32_t round_up_pow2(uint32_t x);
bool align_up(uintptr_t addr, uintptr_t align, uintptr_t *out);

#define TOP ((uintptr_t)1 << (sizeof(uintptr_t) * 8 - 1))   /* highest power of two */
#define SENTINEL ((uintptr_t)0x5a5a5a5a)

#define RUP(x, want) CHECK_MSG(round_up_pow2(x) == (uint32_t)(want), \
    "round_up_pow2(0x%08x): got 0x%08x, want 0x%08x", (unsigned)(x), (unsigned)round_up_pow2(x), (unsigned)(want))

static int al_ok(uintptr_t addr, uintptr_t align, uintptr_t want, int line)
{
    uintptr_t got = SENTINEL;
    if (!align_up(addr, align, &got)) {
        codele_fail(line, "align_up(0x%llx, 0x%llx) returned false, want true with 0x%llx",
                    (unsigned long long)addr, (unsigned long long)align, (unsigned long long)want);
        return 0;
    }
    if (got != want) {
        codele_fail(line, "align_up(0x%llx, 0x%llx): got 0x%llx, want 0x%llx",
                    (unsigned long long)addr, (unsigned long long)align, (unsigned long long)got, (unsigned long long)want);
        return 0;
    }
    return 1;
}
static int al_fail(uintptr_t addr, uintptr_t align, int line)
{
    uintptr_t got = SENTINEL;
    if (align_up(addr, align, &got)) {
        codele_fail(line, "align_up(0x%llx, 0x%llx) returned true (0x%llx), want false",
                    (unsigned long long)addr, (unsigned long long)align, (unsigned long long)got);
        return 0;
    }
    if (got != SENTINEL) {
        codele_fail(line, "align_up(0x%llx, 0x%llx) wrote *out while failing",
                    (unsigned long long)addr, (unsigned long long)align);
        return 0;
    }
    return 1;
}
#define AL(a, al, w) do { if (!al_ok(a, al, w, __LINE__)) return; } while (0)
#define AL_FAIL(a, al) do { if (!al_fail(a, al, __LINE__)) return; } while (0)

static void t_examples(void)
{
    (void)codele_quote; /* only CHECK_STR uses it; silence unused-function */
    CHECK(is_pow2(64));
    CHECK(!is_pow2(0));
    RUP(5, 8);
    RUP(64, 64);
}
static void t_align_examples(void)
{
    AL(13, 8, 16);
    AL(16, 8, 16);
    AL_FAIL(13, 12);
}
static void t_is_pow2_all_bits(void)
{
    int i;
    for (i = 0; i < 32; i++) {
        uint32_t p = (uint32_t)1 << i;
        CHECK_MSG(is_pow2(p), "is_pow2(0x%08x) should be true", (unsigned)p);
        if (i > 1) CHECK_MSG(!is_pow2(p - 1), "is_pow2(0x%08x) should be false", (unsigned)(p - 1));
        if (i > 0) CHECK_MSG(!is_pow2(p + 1), "is_pow2(0x%08x) should be false", (unsigned)(p + 1));
    }
    CHECK(!is_pow2(0xffffffffu));
    CHECK(!is_pow2(0xc0000000u));
}
static void t_rup_zero(void) { RUP(0, 1); }
static void t_rup_small(void)
{
    RUP(1, 1);
    RUP(2, 2);
    RUP(3, 4);
    RUP(1000, 1024);
    RUP(1025, 2048);
}
static void t_rup_top(void)
{
    RUP(0x40000001u, 0x80000000u);
    RUP(0x80000000u, 0x80000000u);
    RUP(0x7fffffffu, 0x80000000u);
}
static void t_rup_too_big(void)
{
    RUP(0x80000001u, 0);
    RUP(0xffffffffu, 0);
    RUP(0xc0000000u, 0);
}
static void t_rup_sweep(void)
{
    int i;
    for (i = 1; i < 32; i++) {
        uint32_t p = (uint32_t)1 << i;
        RUP(p, p);
        RUP(p - 1, i == 1 ? 1 : p);
        if (i < 31) RUP(p + 1, p << 1);
        RUP((p >> 1) + 1, p);
    }
}
static void t_align_bad(void)
{
    AL_FAIL(0, 0);
    AL_FAIL(100, 0);
    AL_FAIL(100, 3);
    AL_FAIL(100, 24);
    AL_FAIL(100, TOP + 1);
    AL_FAIL(100, UINTPTR_MAX);
}
static void t_align_basic(void)
{
    AL(0, 16, 0);
    AL(1, 1, 1);
    AL(1, 16, 16);
    AL(17, 16, 32);
    AL(0x1003, 0x1000, 0x2000);
    AL(0x12345678u, 4096, 0x12346000u);
}
static void t_align_top(void)
{
    AL(UINTPTR_MAX, 1, UINTPTR_MAX);
    AL(UINTPTR_MAX - 3, 4, UINTPTR_MAX - 3);
    AL(UINTPTR_MAX - 5, 4, UINTPTR_MAX - 3);
    AL(1, TOP, TOP);
    AL(TOP, TOP, TOP);
    AL(0, TOP, 0);
}
static void t_align_wrap(void)
{
    AL_FAIL(UINTPTR_MAX - 2, 4);
    AL_FAIL(UINTPTR_MAX, 2);
    AL_FAIL(UINTPTR_MAX - 4094, 4096);
    AL_FAIL(TOP + 1, TOP);
    AL_FAIL(UINTPTR_MAX, TOP);
}

TESTS {
    VISIBLE("is_pow2 and round_up_pow2 examples", t_examples),
    VISIBLE("align_up examples", t_align_examples),
    HIDDEN("is_pow2 around every power of two", t_is_pow2_all_bits),
    HIDDEN("round_up_pow2(0) is 1", t_rup_zero),
    HIDDEN("round_up_pow2 small values", t_rup_small),
    HIDDEN("round_up_pow2 up to 2^31", t_rup_top),
    HIDDEN("round_up_pow2 above 2^31 returns 0", t_rup_too_big),
    HIDDEN("round_up_pow2 around every power of two", t_rup_sweep),
    HIDDEN("align_up rejects non-powers of two", t_align_bad),
    HIDDEN("align_up ordinary addresses", t_align_basic),
    HIDDEN("align_up results that just fit", t_align_top),
    HIDDEN("align_up that would wrap past UINTPTR_MAX", t_align_wrap),
} END_TESTS
