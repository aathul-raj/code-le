#include "test.h"

void rotate(int *a, size_t n, int64_t k);

/* Arrays live between guard words that must survive every call. */
#define GUARD 8
#define MAXN 10007
#define CANARY 0x5eadbeef
static int region[GUARD + MAXN + GUARD];
static int *const arr = region + GUARD;

static void fill(size_t n)
{
    size_t i;
    for (i = 0; i < sizeof region / sizeof region[0]; i++) region[i] = CANARY;
    for (i = 0; i < n; i++) arr[i] = (int)i + 1;
}

static int guards_ok(size_t n)
{
    size_t i;
    for (i = 0; i < GUARD; i++) if (region[i] != CANARY) return 0;
    for (i = GUARD + n; i < sizeof region / sizeof region[0]; i++) if (region[i] != CANARY) return 0;
    return 1;
}

/* Verifies arr is {1..n} rotated right by r (0 <= r < n). */
static int is_rotated(size_t n, size_t r)
{
    size_t i;
    for (i = 0; i < n; i++)
        if (arr[(i + r) % n] != (int)i + 1) return 0;
    return 1;
}

static void show(size_t n)
{
    size_t i;
    (void)codele_quote; /* test.h helper only CHECK_STR uses */
    printf("got {");
    for (i = 0; i < n && i < 16; i++) printf(i ? ", %d" : "%d", arr[i]);
    printf("%s}\n", n > 16 ? ", ..." : "");
}

static void run(size_t n, int64_t k, size_t want_r)
{
    fill(n);
    rotate(n ? arr : NULL, n, k);
    if (!guards_ok(n)) {
        codele_fail(__LINE__, "rotate(n=%u, k=%lld) wrote outside the array", (unsigned)n, (long long)k);
        return;
    }
    if (n && !is_rotated(n, want_r)) {
        show(n);
        codele_fail(__LINE__, "rotate(n=%u, k=%lld): want a right rotation by %u",
                    (unsigned)n, (long long)k, (unsigned)want_r);
    }
}

static void t_right3(void)  { run(7, 3, 3); }
static void t_left2(void)   { run(7, -2, 5); }
static void t_big(void)     { run(7, 10, 3); if (codele_failed) return; run(7, -10, 4); }
static void t_zero(void)    { run(7, 0, 0); if (codele_failed) return; run(7, 14, 0); if (codele_failed) return; run(7, -21, 0); }
static void t_empty(void)   { run(0, 5, 0); if (codele_failed) return; run(0, INT64_MIN, 0); if (codele_failed) return; run(0, -1, 0); }
static void t_one(void)     { run(1, 12345, 0); if (codele_failed) return; run(1, -1, 0); if (codele_failed) return; run(1, INT64_MIN, 0); }
static void t_k_eq_n(void)  { run(9, 9, 0); if (codele_failed) return; run(9, 8, 8); if (codele_failed) return; run(9, -8, 1); }
static void t_min(void)
{
    /* 2^63 mod 7 = 1, so INT64_MIN mod 7 = -1 mod 7 = 6 */
    run(7, INT64_MIN, 6);
    if (codele_failed) return;
    /* 2^63 mod 12 = 8, so INT64_MIN mod 12 = 4 */
    run(12, INT64_MIN, 4);
}
static void t_max(void)
{
    /* INT64_MAX = 2^63 - 1; mod 7 -> 0, mod 12 -> 7 */
    run(7, INT64_MAX, 0);
    if (codele_failed) return;
    run(12, INT64_MAX, 7);
}
static void t_gcd(void)
{
    /* gcd(n, k) > 1 trips up a single-cycle juggling implementation */
    run(12, 8, 8);
    if (codele_failed) return;
    run(12, -3, 9);
    if (codele_failed) return;
    run(10, 4, 4);
}
static void t_two(void)     { run(2, 1, 1); if (codele_failed) return; run(2, -1, 1); if (codele_failed) return; run(2, 3, 1); }
static void t_large(void)
{
    static const int64_t ks[] = {1, -1, 5000, -5003, 10006, 10007 * 3 + 17, -(int64_t)10007 * 1000000 - 2};
    static const size_t want[] = {1, 10006, 5000, 5004, 10006, 17, 10005};
    size_t i;
    for (i = 0; i < sizeof ks / sizeof ks[0]; i++) {
        run(MAXN, ks[i], want[i]);
        if (codele_failed) return;
    }
    run(10000, 2500, 2500);
}

TESTS {
    VISIBLE("rotate right by 3", t_right3),
    VISIBLE("rotate left by 2 (k = -2)", t_left2),
    VISIBLE("|k| larger than n", t_big),
    HIDDEN("multiples of n are a no-op", t_zero),
    HIDDEN("n = 0 with a NULL array", t_empty),
    HIDDEN("single element", t_one),
    HIDDEN("k = n - 1 and k = -(n - 1)", t_k_eq_n),
    HIDDEN("k = INT64_MIN", t_min),
    HIDDEN("k = INT64_MAX", t_max),
    HIDDEN("n and k share a common factor", t_gcd),
    HIDDEN("two elements", t_two),
    HIDDEN("10007 elements, assorted k", t_large),
} END_TESTS
