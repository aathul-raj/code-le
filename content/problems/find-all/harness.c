#include "test.h"

size_t find_all(const char *hay, const char *needle, size_t *out, size_t cap);

#define MAXOUT 2000002
#define GUARD 8
#define CANARY ((size_t)0x5a5a5a5au)
/* Big buffers live on the heap: large static arrays make the wasm build slow. */
static size_t *area, *out;

/* Fills the guards and the first cap slots of out with the canary. */
static void reset(size_t cap)
{
    size_t i;
    if (!area) {
        area = malloc((MAXOUT + 2 * GUARD) * sizeof *area);
        out = area + GUARD;
    }
    for (i = 0; i < cap + 2 * GUARD; i++) area[i] = CANARY;
}

static int guards_ok(size_t cap)
{
    size_t i;
    for (i = 0; i < GUARD; i++)
        if (area[i] != CANARY || out[cap + i] != CANARY) return 0;
    return 1;
}

/* Checks count and offsets against an explicit list. */
#define EXPECT(hay, needle, cap, total, ...)                                  \
    do {                                                                      \
        static const size_t want_[] = {__VA_ARGS__};                          \
        size_t got_, k_, nw_ = (total) < (cap) ? (total) : (cap);             \
        reset(cap);                                                           \
        got_ = find_all(hay, needle, out, cap);                               \
        CHECK_MSG(guards_ok(cap), "wrote outside out[0..cap-1] (cap=%zu)", (size_t)(cap)); \
        CHECK_MSG(got_ == (total), "find_all(\"%.30s\", \"%.30s\") returned %zu, want %zu", \
                  hay, needle, got_, (size_t)(total));                        \
        for (k_ = 0; k_ < nw_; k_++)                                          \
            CHECK_MSG(out[k_] == want_[k_], "out[%zu] = %zu, want %zu", k_, out[k_], want_[k_]); \
    } while (0)

static void t_aba(void)     { EXPECT("abababa", "aba", 8, 3, 0, 2, 4); }
static void t_aa(void)      { EXPECT("aaaa", "aa", 8, 3, 0, 1, 2); }
static void t_cap(void)     { EXPECT("aaaa", "aa", 1, 3, 0); }
static void t_longer(void)  { EXPECT("abc", "abcd", 8, 0, 0); }
static void t_empty_needle(void) { EXPECT("ab", "", 8, 3, 0, 1, 2); EXPECT("", "", 8, 1, 0); }
static void t_empty_hay(void)    { EXPECT("", "a", 8, 0, 0); }
static void t_cap_zero(void)
{
    (void)codele_quote;
    CHECK_INT(find_all("banana", "ana", NULL, 0), 2);
    EXPECT("banana", "ana", 0, 2, 0);
}
static void t_whole(void)   { EXPECT("needle", "needle", 8, 1, 0); }
static void t_border(void)
{
    /* fail table has nested borders: aabaa -> 2 -> 1 */
    EXPECT("aabaabaabaacaabaa", "aabaa", 8, 4, 0, 3, 6, 12);
    EXPECT("abacabadabacaba", "abacaba", 8, 2, 0, 8);
}
static void t_high_bytes(void) { EXPECT("\xff\xfe\xff\xfe\xff", "\xff\xfe\xff", 8, 2, 0, 2); }

/* Reference: naive search, used only on small random inputs. */
static size_t naive(const char *h, const char *nd, size_t *o)
{
    size_t n = strlen(h), m = strlen(nd), i, c = 0;
    for (i = 0; i + m <= n; i++)
        if (memcmp(h + i, nd, m) == 0) o[c++] = i;
    return c;
}

static uint32_t rng = 99;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static void t_random(void)
{
    static char h[301], nd[9];
    static size_t ref[301];
    int t;
    for (t = 0; t < 500; t++) {
        size_t n = rnd() % 300, m = 1 + rnd() % 8, i, c, got;
        for (i = 0; i < n; i++) h[i] = (char)('a' + rnd() % 2);
        for (i = 0; i < m; i++) nd[i] = (char)('a' + rnd() % 2);
        h[n] = nd[m] = 0;
        c = naive(h, nd, ref);
        reset(301);
        got = find_all(h, nd, out, 301);
        CHECK_MSG(got == c, "find_all(\"%.40s...\", \"%s\") = %zu, want %zu", h, nd, got, c);
        for (i = 0; i < c; i++)
            CHECK_MSG(out[i] == ref[i], "\"%s\": out[%zu] = %zu, want %zu", nd, i, out[i], ref[i]);
        CHECK_MSG(guards_ok(301), "wrote past out[cap - 1]");
    }
}

static char *bigh, *bign;
static void big_alloc(void)
{
    bigh = malloc(2000001);
    bign = malloc(100001);
}

static void t_near_miss(void)
{
    big_alloc();
    /* hay = a^2000000, needle = a^99999 b: every offset matches 99999 bytes
       before failing. */
    memset(bigh, 'a', 2000000); bigh[2000000] = 0;
    memset(bign, 'a', 99999); bign[99999] = 'b'; bign[100000] = 0;
    reset(10);
    CHECK_INT(find_all(bigh, bign, out, 10), 0);
}

static void t_all_match(void)
{
    big_alloc();
    /* hay = a^2000000, needle = a^100000: 1900001 overlapping matches. */
    size_t got, i;
    memset(bigh, 'a', 2000000); bigh[2000000] = 0;
    memset(bign, 'a', 100000); bign[100000] = 0;
    reset(MAXOUT);
    got = find_all(bigh, bign, out, MAXOUT);
    CHECK_INT(got, 1900001);
    for (i = 0; i < got; i++)
        CHECK_MSG(out[i] == i, "out[%zu] = %zu, want %zu", i, out[i], i);
    CHECK_MSG(guards_ok(MAXOUT), "wrote past out[cap - 1]");
}

static void t_periodic(void)
{
    big_alloc();
    /* hay = (ab)^1000000, needle = (ab)^49999 a b b: long partial matches
       that fall back to a shorter border on every period. */
    size_t i, got;
    for (i = 0; i < 2000000; i++) bigh[i] = (char)("ab"[i & 1]);
    bigh[2000000] = 0;
    for (i = 0; i < 99998; i++) bign[i] = (char)("ab"[i & 1]);
    bign[99998] = 'a'; bign[99999] = 'b'; bign[100000] = 0;
    reset(MAXOUT);
    got = find_all(bigh, bign, out, MAXOUT);
    CHECK_INT(got, (2000000 - 100000) / 2 + 1);
    CHECK_INT(out[0], 0);
    CHECK_INT(out[got - 1], 1900000);
    bign[99999] = 'b'; bign[99998] = 'b'; /* ...abb: never matches */
    CHECK_INT(find_all(bigh, bign, out, MAXOUT), 0);
}

TESTS {
    VISIBLE("aba in abababa", t_aba),
    VISIBLE("overlapping aa in aaaa", t_aa),
    VISIBLE("more matches than cap", t_cap),
    VISIBLE("needle longer than hay", t_longer),
    VISIBLE("empty needle", t_empty_needle),
    HIDDEN("empty hay", t_empty_hay),
    HIDDEN("cap 0 with NULL out", t_cap_zero),
    HIDDEN("needle equals hay", t_whole),
    HIDDEN("needles with nested borders", t_border),
    HIDDEN("bytes >= 0x80", t_high_bytes),
    HIDDEN("500 random small searches", t_random),
    HIDDEN("near-miss at every offset (2M hay, 100K needle)", t_near_miss),
    HIDDEN("1.9M overlapping matches", t_all_match),
    HIDDEN("periodic text with long partial matches", t_periodic),
} END_TESTS
