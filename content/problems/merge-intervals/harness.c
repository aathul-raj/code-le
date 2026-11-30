#include <limits.h>
#include "test.h"
#include "problem.h"

#define MAXN 20000
#define GUARD 4
/* [GUARD sentinels][n intervals][GUARD sentinels] */
static struct interval area[MAXN + 2 * GUARD];
static struct interval *const buf = area + GUARD;

static void load(const struct interval *src, size_t n)
{
    size_t i;
    for (i = 0; i < sizeof area / sizeof area[0]; i++) {
        area[i].lo = 0x5a5a5a5a;
        area[i].hi = -0x5a5a5a5a;
    }
    for (i = 0; i < n; i++)
        buf[i] = src[i];
}

static int guards_ok(size_t n)
{
    size_t i;
    for (i = 0; i < GUARD; i++) {
        if (area[i].lo != 0x5a5a5a5a || area[i].hi != -0x5a5a5a5a) return 0;
        if (buf[n + i].lo != 0x5a5a5a5a || buf[n + i].hi != -0x5a5a5a5a) return 0;
    }
    return 1;
}

/* Runs merge_intervals on a copy of src and compares the result with want. */
#define EXPECT(src, n, want, wn)                                                  \
    do {                                                                          \
        size_t k_, j_;                                                            \
        load(src, n);                                                             \
        k_ = merge_intervals(buf, n);                                             \
        CHECK_MSG(guards_ok(n), "wrote outside v[0..n-1]");                       \
        CHECK_MSG(k_ == (wn), "returned %zu intervals, want %zu", k_, (size_t)(wn)); \
        for (j_ = 0; j_ < k_; j_++)                                               \
            CHECK_MSG(buf[j_].lo == (want)[j_].lo && buf[j_].hi == (want)[j_].hi, \
                      "v[%zu] = [%d, %d], want [%d, %d]", j_, buf[j_].lo,         \
                      buf[j_].hi, (want)[j_].lo, (want)[j_].hi);                 \
    } while (0)

#define LEN(a) (sizeof(a) / sizeof((a)[0]))

static void t_example(void)
{
    static const struct interval in[] = {{1, 3}, {8, 10}, {2, 6}, {15, 18}};
    static const struct interval out[] = {{1, 6}, {8, 10}, {15, 18}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_shared_point(void)
{
    static const struct interval in[] = {{4, 5}, {1, 4}};
    static const struct interval out[] = {{1, 5}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_adjacent(void)
{
    static const struct interval in[] = {{3, 4}, {1, 2}};
    static const struct interval out[] = {{1, 2}, {3, 4}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_contained(void)
{
    static const struct interval in[] = {{2, 3}, {1, 10}, {4, 9}};
    static const struct interval out[] = {{1, 10}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_empty(void)
{
    (void)codele_quote; /* test.h helper unused by this harness */
    CHECK_INT(merge_intervals(NULL, 0), 0);
    load(NULL, 0);
    CHECK_INT(merge_intervals(buf, 0), 0);
    CHECK_MSG(guards_ok(0), "wrote into an empty array");
}

static void t_single(void)
{
    static const struct interval in[] = {{-7, -7}};
    EXPECT(in, LEN(in), in, 1);
}

static void t_same_lo(void)
{
    static const struct interval in[] = {{5, 6}, {5, 9}, {5, 5}, {0, 1}};
    static const struct interval out[] = {{0, 1}, {5, 9}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_chain(void)
{
    static const struct interval in[] = {{9, 12}, {1, 3}, {3, 5}, {5, 7}, {7, 9}, {20, 21}};
    static const struct interval out[] = {{1, 12}, {20, 21}};
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_extremes(void)
{
    static const struct interval in[] = {
        {2000000000, 2000000000}, {-2000000000, -1999999999}, {0, 0},
        {INT_MAX, INT_MAX}, {INT_MIN, INT_MIN}, {1999999999, 2000000000},
        {-5, 5}, {INT_MIN, -2000000000},
    };
    static const struct interval out[] = {
        {INT_MIN, -1999999999}, {-5, 5}, {1999999999, 2000000000}, {INT_MAX, INT_MAX},
    };
    EXPECT(in, LEN(in), out, LEN(out));
}

static void t_whole_range(void)
{
    static const struct interval in[] = {{100, 200}, {INT_MIN, INT_MAX}, {-300, -1}, {INT_MAX, INT_MAX}};
    static const struct interval out[] = {{INT_MIN, INT_MAX}};
    EXPECT(in, LEN(in), out, LEN(out));
}

/* Deterministic LCG so the test is the same on every platform. */
static uint32_t rng = 12345;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng; }

/* A value spread uniformly over the whole int range. */
static int any_int(void) { return (int)((int64_t)rnd() - 2147483648LL); }

static void t_random_huge(void)
{
    /* 2000 short intervals scattered over the full int range: the reference
       answer is computed with an overflow-free insertion sort. */
    static struct interval in[2000], ref[2000];
    size_t n = 2000, i, j, k;
    for (i = 0; i < n; i++) {
        int lo = any_int();
        int len = (int)(rnd() % 3000000u);
        in[i].lo = lo;
        in[i].hi = lo > INT_MAX - len ? INT_MAX : lo + len;
    }
    for (i = 0; i < n; i++) ref[i] = in[i];
    for (i = 1; i < n; i++) {
        struct interval x = ref[i];
        for (j = i; j > 0 && ref[j - 1].lo > x.lo; j--) ref[j] = ref[j - 1];
        ref[j] = x;
    }
    k = 0;
    for (i = 1; i < n; i++) {
        if (ref[i].lo <= ref[k].hi) { if (ref[i].hi > ref[k].hi) ref[k].hi = ref[i].hi; }
        else ref[++k] = ref[i];
    }
    EXPECT(in, n, ref, k + 1);
}

static void t_random_small(void)
{
    /* 20000 intervals packed into [0, 100000): lots of overlap. */
    static struct interval in[MAXN];
    static struct interval ref[MAXN];
    size_t n = MAXN, i, k = 0;
    int x;
    for (i = 0; i < n; i++) {
        int lo = (int)(rnd() % 100000u);
        int hi = lo + (int)(rnd() % 4u);
        if (hi > 99999) hi = 99999;
        in[i].lo = lo; in[i].hi = hi;
    }
    /* Reference: sweep by lo using the widest hi seen for each lo. */
    {
        static int maxhi[100000];
        int cur_lo = -1, cur_hi = -1;
        for (x = 0; x < 100000; x++) maxhi[x] = -1;
        for (i = 0; i < n; i++) if (in[i].hi > maxhi[in[i].lo]) maxhi[in[i].lo] = in[i].hi;
        for (x = 0; x < 100000; x++) {
            if (maxhi[x] < 0) continue;
            if (cur_lo >= 0 && x <= cur_hi) { if (maxhi[x] > cur_hi) cur_hi = maxhi[x]; }
            else {
                if (cur_lo >= 0) { ref[k].lo = cur_lo; ref[k].hi = cur_hi; k++; }
                cur_lo = x; cur_hi = maxhi[x];
            }
        }
        ref[k].lo = cur_lo; ref[k].hi = cur_hi; k++;
    }
    EXPECT(in, n, ref, k);
}

TESTS {
    VISIBLE("statement example", t_example),
    VISIBLE("intervals sharing one point merge", t_shared_point),
    VISIBLE("adjacent intervals stay separate", t_adjacent),
    VISIBLE("interval inside another", t_contained),
    HIDDEN("n == 0", t_empty),
    HIDDEN("single interval", t_single),
    HIDDEN("several intervals with the same lo", t_same_lo),
    HIDDEN("chain of intervals touching end to start", t_chain),
    HIDDEN("endpoints near INT_MIN and INT_MAX", t_extremes),
    HIDDEN("[INT_MIN, INT_MAX] swallows everything", t_whole_range),
    HIDDEN("random intervals over the full int range", t_random_huge),
    HIDDEN("20000 dense overlapping intervals", t_random_small),
} END_TESTS
