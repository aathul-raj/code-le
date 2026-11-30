#include "test.h"
#include "problem.h"

static struct trie T;
static char lcp_buf[TRIE_MAX_WORD + 1 + 8];

/* init over garbage, so trie_init cannot rely on zeroed memory */
static void fresh(void)
{
    memset(&T, 0xa5, sizeof T);
    trie_init(&T);
}

static const char *lcp(void)
{
    memset(lcp_buf, 0x5a, sizeof lcp_buf);
    trie_lcp(&T, lcp_buf);
    return lcp_buf;
}

#define INS(w) CHECK_MSG(trie_insert(&T, w), "trie_insert(\"%s\") returned false", w)
#define COUNT(p, n) CHECK_MSG(trie_count_prefix(&T, p) == (size_t)(n), \
        "trie_count_prefix(\"%s\") = %zu, want %zu", p, trie_count_prefix(&T, p), (size_t)(n))

static void t_example_count(void)
{
    fresh();
    INS("car"); INS("cart"); INS("care"); INS("dog");
    COUNT("car", 3); COUNT("ca", 3); COUNT("cart", 1); COUNT("", 4);
    COUNT("cars", 0); COUNT("d", 1); COUNT("dogs", 0); COUNT("x", 0);
}
static void t_example_lcp(void)
{
    fresh();
    INS("flower"); INS("flow"); INS("flight");
    CHECK_STR(lcp(), "fl");
}
static void t_lcp_word_ends(void)
{
    fresh();
    INS("cart"); INS("car");
    CHECK_STR(lcp(), "car");
}
static void t_lcp_single(void)
{
    fresh();
    INS("same");
    CHECK_STR(lcp(), "same");
}
static void t_lcp_empty_word(void)
{
    fresh();
    INS("abc"); INS("");
    CHECK_STR(lcp(), "");
    COUNT("", 2); COUNT("a", 1);
}
static void t_empty_set(void)
{
    fresh();
    CHECK_STR(lcp(), "");
    COUNT("", 0); COUNT("a", 0);
}
static void t_only_empty_word(void)
{
    fresh();
    INS(""); INS("");
    COUNT("", 1); COUNT("a", 0);
    CHECK_STR(lcp(), "");
}
static void t_duplicates(void)
{
    fresh();
    INS("abc"); INS("abc"); INS("ab"); INS("abc"); INS("ab");
    COUNT("", 2); COUNT("a", 2); COUNT("abc", 1); COUNT("ab", 2);
    CHECK_STR(lcp(), "ab");
}
static void t_prefix_is_word(void)
{
    fresh();
    INS("a"); INS("ab"); INS("abc"); INS("abcd");
    COUNT("a", 4); COUNT("ab", 3); COUNT("abc", 2); COUNT("abcd", 1); COUNT("abcde", 0);
    CHECK_STR(lcp(), "a");
}
static void t_long_words(void)
{
    static char w1[TRIE_MAX_WORD + 1], w2[TRIE_MAX_WORD + 1];
    fresh();
    memset(w1, 'q', TRIE_MAX_WORD); w1[TRIE_MAX_WORD] = 0;
    memcpy(w2, w1, sizeof w1); w2[TRIE_MAX_WORD - 1] = 'r';
    INS(w1); INS(w2);
    CHECK_STR(lcp(), "qqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqqq");
    COUNT(w1, 1); COUNT(w2, 1);
    w2[TRIE_MAX_WORD - 1] = 0;
    COUNT(w2, 2);
}

static void t_pool_exact(void)
{
    /* 8 words of 63 letters with distinct first letters use 504 nodes;
       with the root that is 505, leaving 7. */
    static char w[TRIE_MAX_WORD + 1];
    int k;
    fresh();
    for (k = 0; k < 8; k++) {
        memset(w, 'a' + k, TRIE_MAX_WORD); w[TRIE_MAX_WORD] = 0;
        INS(w);
    }
    CHECK_MSG(!trie_insert(&T, "zzzzzzzz"), "inserting 8 new letters with 7 nodes left should fail");
    COUNT("", 8); COUNT("z", 0);
    CHECK_STR(lcp(), "");
    INS("zzzzzzz"); /* exactly 7: must fit, so the failed insert left nothing behind */
    COUNT("", 9); COUNT("z", 1); COUNT("zzzzzzz", 1);
    CHECK_MSG(!trie_insert(&T, "y"), "pool is full, \"y\" needs a node");
    INS("zzz");      /* already a prefix: needs no node */
    INS("aaaa");
    INS("zzzzzzz");  /* duplicate */
    COUNT("", 11); COUNT("zz", 2); COUNT("a", 2);
}

static void t_pool_fail_keeps_counts(void)
{
    /* A failing insert that shares a long prefix with an existing word must
       not leave the shared nodes' counts bumped. */
    static char w[TRIE_MAX_WORD + 1];
    int k;
    fresh();
    for (k = 0; k < 8; k++) {
        memset(w, 'a' + k, TRIE_MAX_WORD); w[TRIE_MAX_WORD] = 0;
        INS(w);
    }
    INS("zzzzzz"); /* 6 nodes: 1 left */
    memset(w, 'a', TRIE_MAX_WORD); w[TRIE_MAX_WORD] = 0;
    w[10] = 'b'; w[11] = 0; /* "aaaaaaaaaab" needs 1 node: fits */
    INS(w);
    COUNT("aaaaaaaaaa", 2);
    w[11] = 'c'; w[12] = 0; /* "aaaaaaaaaabc" needs 1 more: pool empty */
    CHECK_MSG(!trie_insert(&T, w), "pool is full, insert should fail");
    COUNT("aaaaaaaaaa", 2); COUNT("aaaaaaaaaab", 1); COUNT("a", 2); COUNT("", 10);
    w[11] = 0;
    COUNT(w, 1);
}

/* Random words over a small alphabet, checked against a brute-force list. */
static uint32_t rng = 4242;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static char words[400][8];
static int nwords;

static int has_word(const char *w)
{
    int i;
    for (i = 0; i < nwords; i++) if (strcmp(words[i], w) == 0) return 1;
    return 0;
}

static void t_random(void)
{
    char w[8];
    int k, i;
    fresh();
    nwords = 0;
    for (k = 0; k < 150; k++) {
        int len = 1 + (int)(rnd() % 6);
        for (i = 0; i < len; i++) w[i] = (char)('a' + rnd() % 3);
        w[len] = 0;
        CHECK_MSG(trie_insert(&T, w), "insert \"%s\" failed", w);
        if (!has_word(w)) strcpy(words[nwords++], w);
    }
    for (k = 0; k < 300; k++) {
        size_t want_n = 0;
        int len = (int)(rnd() % 5);
        for (i = 0; i < len; i++) w[i] = (char)('a' + rnd() % 3);
        w[len] = 0;
        for (i = 0; i < nwords; i++) if (strncmp(words[i], w, (size_t)len) == 0) want_n++;
        COUNT(w, want_n);
    }
}

static void t_lcp_branch(void)
{
    fresh();
    INS("stemabc"); INS("stemab"); INS("stemb"); INS("stemzzzz");
    CHECK_STR(lcp(), "stem");
    INS("st");
    CHECK_STR(lcp(), "st");
    INS("x");
    CHECK_STR(lcp(), "");
}

TESTS {
    VISIBLE("prefix counts from the example", t_example_count),
    VISIBLE("lcp of flower, flow, flight", t_example_lcp),
    VISIBLE("lcp stops where a word ends", t_lcp_word_ends),
    HIDDEN("lcp of a single word", t_lcp_single),
    HIDDEN("empty word in the set", t_lcp_empty_word),
    HIDDEN("empty set", t_empty_set),
    HIDDEN("only the empty word, inserted twice", t_only_empty_word),
    HIDDEN("duplicate inserts do not double count", t_duplicates),
    HIDDEN("chain of words that prefix each other", t_prefix_is_word),
    HIDDEN("63-letter words", t_long_words),
    HIDDEN("pool runs out: failed insert leaves no trace", t_pool_exact),
    HIDDEN("failed insert on a shared path keeps counts", t_pool_fail_keeps_counts),
    HIDDEN("lcp shrinks as words are added", t_lcp_branch),
    HIDDEN("random words vs brute force", t_random),
} END_TESTS
