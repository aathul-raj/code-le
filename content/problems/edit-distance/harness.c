#include "test.h"

size_t edit_distance(const char *a, const char *b, size_t *work, size_t nwork);

#define MAXW 100001
#define GUARD 8
#define CANARY ((size_t)0x5a5a5a5au)
static size_t area[MAXW + GUARD];

/* Calls edit_distance with exactly min(m, n) + 1 work slots, followed by
   guard slots that must survive. */
static size_t dist(const char *a, const char *b, int *guards_ok)
{
    size_t m = strlen(a), n = strlen(b), w = (m < n ? m : n) + 1, i, d;
    size_t *work = area + (MAXW - w); /* end of work == start of guards */
    for (i = 0; i < MAXW + GUARD; i++) area[i] = CANARY;
    d = edit_distance(a, b, work, w);
    *guards_ok = 1;
    for (i = MAXW; i < MAXW + GUARD; i++)
        if (area[i] != CANARY) *guards_ok = 0;
    return d;
}

#define EXPECT(a, b, want)                                                    \
    do {                                                                      \
        int ok_;                                                              \
        size_t d_ = dist(a, b, &ok_);                                         \
        CHECK_MSG(ok_, "wrote past work[nwork - 1]");                         \
        CHECK_MSG(d_ == (size_t)(want), "edit_distance(\"%.40s\", \"%.40s\") = %zu, want %zu", \
                  a, b, d_, (size_t)(want));                                  \
    } while (0)

static void t_kitten(void) { EXPECT("kitten", "sitting", 3); EXPECT("sitting", "kitten", 3); }
static void t_flaw(void)   { EXPECT("flaw", "lawn", 2); }
static void t_empty_one(void) { EXPECT("", "abc", 3); EXPECT("abc", "", 3); }
static void t_swap(void)   { EXPECT("ab", "ba", 2); }
static void t_both_empty(void) { (void)codele_quote; EXPECT("", "", 0); }
static void t_equal(void)  { EXPECT("same string", "same string", 0); }
static void t_disjoint(void) { EXPECT("aaaa", "bbbbbbb", 7); EXPECT("bbbbbbb", "aaaa", 7); }
static void t_classic(void)
{
    EXPECT("intention", "execution", 5);
    EXPECT("saturday", "sunday", 3);
    EXPECT("sunday", "saturday", 3);
    EXPECT("a", "a", 0);
    EXPECT("a", "b", 1);
}
static void t_short_first(void)
{
    /* The shorter string comes first, so a row sized by b overflows work. */
    EXPECT("abc", "xxabcxxxxxxxxxxxxxxxxxxxxxxxxxx", 28);
    EXPECT("", "0123456789abcdef", 16);
}
static void t_high_bytes(void)
{
    /* UTF-8 "é" is two bytes; changing it to "e" is a substitute + delete. */
    EXPECT("caf\xc3\xa9", "cafe", 2);
    EXPECT("\xff\x80", "\x80\xff", 2);
}

/* Reference for the big tests: plain full two-row DP on the harness side. */
static size_t ref_row[2][2001];
static size_t ref(const char *a, const char *b)
{
    size_t m = strlen(a), n = strlen(b), i, j;
    size_t *prev = ref_row[0], *cur = ref_row[1], *t;
    for (j = 0; j <= n; j++) prev[j] = j;
    for (i = 1; i <= m; i++) {
        cur[0] = i;
        for (j = 1; j <= n; j++) {
            size_t s = prev[j - 1] + (a[i - 1] != b[j - 1]);
            if (prev[j] + 1 < s) s = prev[j] + 1;
            if (cur[j - 1] + 1 < s) s = cur[j - 1] + 1;
            cur[j] = s;
        }
        t = prev; prev = cur; cur = t;
    }
    return prev[n];
}

static uint32_t rng = 7;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static char sa[3001], sb[3001];

static void t_random_pairs(void)
{
    int k;
    for (k = 0; k < 200; k++) {
        size_t m = rnd() % 40, n = rnd() % 40, i;
        unsigned alpha = 2 + rnd() % 4;
        for (i = 0; i < m; i++) sa[i] = (char)('a' + rnd() % alpha);
        for (i = 0; i < n; i++) sb[i] = (char)('a' + rnd() % alpha);
        sa[m] = sb[n] = 0;
        EXPECT(sa, sb, ref(sa, sb));
    }
}

static void t_big_related(void)
{
    /* b is a mutated copy of a, and the longer of the two. */
    size_t i, n = 0;
    for (i = 0; i < 1500; i++) sa[i] = (char)('a' + rnd() % 4);
    sa[1500] = 0;
    for (i = 0; i < 1500 && n < 2000; i++) {
        unsigned r = rnd() % 20;
        if (r == 0) continue;                       /* delete */
        if (r == 1) sb[n++] = (char)('a' + rnd() % 4); /* insert */
        if (r == 2) { sb[n++] = 'z'; continue; }   /* substitute */
        sb[n++] = sa[i];
    }
    while (n < 1700) sb[n++] = 'q';
    sb[n] = 0;
    EXPECT(sa, sb, ref(sa, sb));
}

static char longs[100001];
static void t_long_vs_short(void)
{
    /* 100000 x 20: fine in O(m * n) time, but only 21 work slots. */
    size_t i;
    for (i = 0; i < 100000; i++) longs[i] = (char)('a' + i % 26);
    longs[100000] = 0;
    EXPECT("abcdefghijklmnopqrst", longs, 99980);
    EXPECT(longs, "zzzzzzzzzzzzzzzzzzzz", 99980); /* every z can be kept */
}

TESTS {
    VISIBLE("kitten / sitting", t_kitten),
    VISIBLE("flaw / lawn", t_flaw),
    VISIBLE("one empty string", t_empty_one),
    VISIBLE("swapped pair costs 2", t_swap),
    HIDDEN("both empty", t_both_empty),
    HIDDEN("identical strings", t_equal),
    HIDDEN("no bytes in common", t_disjoint),
    HIDDEN("classic textbook pairs", t_classic),
    HIDDEN("shorter string passed first", t_short_first),
    HIDDEN("bytes >= 0x80", t_high_bytes),
    HIDDEN("200 random small pairs", t_random_pairs),
    HIDDEN("1500 x 1700 related strings", t_big_related),
    HIDDEN("100000-byte string vs 20 bytes", t_long_vs_short),
} END_TESTS
