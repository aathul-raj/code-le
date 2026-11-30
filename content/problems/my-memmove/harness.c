#include "test.h"

void *my_memmove(void *dst, const void *src, size_t n);

/* Every buffer is filled with a recognisable pattern. The expected result
   is computed with a private copy, and every byte outside the destination
   range must keep its original value (that's the canary check). */
#define N 4096
static unsigned char buf[N], orig[N], want[N];
static unsigned char other[256], other_orig[256];

static void pattern(void)
{
    size_t i;
    for (i = 0; i < N; i++) buf[i] = (unsigned char)(i * 31 + 7 + (i >> 8));
    memcpy(orig, buf, N);
    for (i = 0; i < sizeof other; i++) other[i] = (unsigned char)(0xa0 ^ i);
    memcpy(other_orig, other, sizeof other);
}

/* Moves inside buf and checks a window of 64 bytes either side of both
   ranges against the model (pattern() keeps the rest pristine anyway). */
static int move_ok(size_t d, size_t s, size_t n)
{
    size_t i, lo = d < s ? d : s, hi = (d > s ? d : s) + n;
    void *r;
    lo = lo > 64 ? lo - 64 : 0;
    hi = hi + 64 < N ? hi + 64 : N;
    if (!orig[1]) pattern();
    memcpy(buf + lo, orig + lo, hi - lo);
    memcpy(want + lo, orig + lo, hi - lo);
    for (i = 0; i < n; i++) want[d + i] = orig[s + i];
    r = my_memmove(buf + d, buf + s, n);
    if (r != buf + d) {
        codele_fail(__LINE__, "move(dst=%u, src=%u, n=%u): did not return dst",
                    (unsigned)d, (unsigned)s, (unsigned)n);
        return 0;
    }
    for (i = lo; i < hi; i++) {
        if (buf[i] != want[i]) {
            int inside = i >= d && i < d + n;
            codele_fail(__LINE__, "move(dst=%u, src=%u, n=%u): byte %u %s: got 0x%02x, want 0x%02x",
                        (unsigned)d, (unsigned)s, (unsigned)n, (unsigned)i,
                        inside ? "of the result is wrong" : "outside dst was modified",
                        buf[i], want[i]);
            return 0;
        }
    }
    return 1;
}

static void t_example(void)
{
    char s[] = "abcdefgh";
    (void)codele_quote;
    CHECK(my_memmove(s + 2, s, 5) == s + 2);
    CHECK_STR(s, "ababcdeh");
    my_memmove(s, s + 3, 5);
    CHECK_STR(s, "bcdehdeh");
    my_memmove(s, s, 8);
    CHECK_STR(s, "bcdehdeh");
}

static void t_disjoint(void)
{
    pattern();
    CHECK(my_memmove(other, buf + 100, 200) == other);
    CHECK_MEM(other, orig + 100, 200);
    CHECK_MEM(other + 200, other_orig + 200, 56);
    CHECK_MEM(buf, orig, N);
}

static void t_shift_right(void) { if (!move_ok(101, 100, 50)) return; }
static void t_shift_left(void)  { if (!move_ok(100, 101, 50)) return; }
static void t_zero(void)
{
    pattern();
    my_memmove(buf + 10, buf + 20, 0);
    my_memmove(other, buf, 0);
    CHECK_MEM(buf, orig, N);
    CHECK_MEM(other, other_orig, sizeof other);
}
static void t_same(void)        { if (!move_ok(64, 64, 300)) return; }
static void t_almost_full(void)
{
    if (!move_ok(1, 0, N - 1)) return;
    if (!move_ok(0, 1, N - 1)) return;
}
static void t_adjacent(void)
{
    if (!move_ok(200, 100, 100)) return;   /* dst starts right where src ends */
    if (!move_ok(100, 200, 100)) return;
}
static void t_one_byte(void)
{
    if (!move_ok(5, 6, 1)) return;
    if (!move_ok(6, 5, 1)) return;
    if (!move_ok(N - 1, 0, 1)) return;
}
static void t_exhaustive(void)
{
    size_t d, s, n;
    for (d = 0; d < 20; d++)
        for (s = 0; s < 20; s++)
            for (n = 0; n <= 24; n++)
                if (!move_ok(1000 + d, 1000 + s, n)) return;
}
static void t_big_overlap(void)
{
    if (!move_ok(1000, 3, 3000)) return;
    if (!move_ok(7, 1001, 3000)) return;
}
static void t_stack_to_static(void)
{
    unsigned char local[64];
    size_t i;
    for (i = 0; i < sizeof local; i++) local[i] = (unsigned char)(200 - i);
    pattern();
    CHECK(my_memmove(other + 10, local, 64) == other + 10);
    CHECK_MEM(other + 10, local, 64);
    CHECK_MEM(other, other_orig, 10);
    CHECK_MEM(other + 74, other_orig + 74, sizeof other - 74);
    CHECK(my_memmove(local, other_orig, 64) == local);
    CHECK_MEM(local, other_orig, 64);
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("non-overlapping arrays", t_disjoint),
    VISIBLE("dst one byte after src", t_shift_right),
    HIDDEN("dst one byte before src", t_shift_left),
    HIDDEN("n = 0 touches nothing", t_zero),
    HIDDEN("dst == src", t_same),
    HIDDEN("overlap by all but one byte, both directions", t_almost_full),
    HIDDEN("regions touching end to end", t_adjacent),
    HIDDEN("single byte moves", t_one_byte),
    HIDDEN("every small offset and length", t_exhaustive),
    HIDDEN("3000-byte overlapping moves", t_big_overlap),
    HIDDEN("between stack and static buffers", t_stack_to_static),
} END_TESTS
