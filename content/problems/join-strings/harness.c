#include "test.h"
#include "problem.h"

/* ---- a checking allocator ---- */
#define MAXB 64
#define GUARD 16
static struct { unsigned char *p; size_t n; } live[MAXB];
static int nlive, ncalls, fail_at = -1;
static size_t last_size;
static const char *alloc_err;

void *mem_alloc(size_t size)
{
    unsigned char *p;
    int i;
    ncalls++;
    last_size = size;
    if (ncalls == fail_at) return NULL;
    if (size > 1000000) { alloc_err = "mem_alloc asked for more than 1 MB"; return NULL; }
    p = malloc(size + GUARD);
    if (!p) return NULL;
    memset(p, 0xcd, size);
    memset(p + size, 0xab, GUARD);
    for (i = 0; i < MAXB; i++)
        if (!live[i].p) { live[i].p = p; live[i].n = size; nlive++; return p; }
    alloc_err = "too many live blocks";
    return p;
}

void mem_free(void *ptr)
{
    int i;
    size_t k;
    if (!ptr) return;
    for (i = 0; i < MAXB; i++)
        if (live[i].p == ptr) {
            for (k = 0; k < GUARD; k++)
                if (live[i].p[live[i].n + k] != 0xab) {
                    if (!alloc_err) alloc_err = "wrote past the end of an allocated block";
                    break;
                }
            memset(live[i].p, 0xdd, live[i].n + GUARD);
            free(live[i].p);
            live[i].p = NULL;
            nlive--;
            return;
        }
    if (!alloc_err) alloc_err = "mem_free of a pointer mem_alloc never returned (or freed twice)";
}

static size_t block_size(const void *ptr)
{
    int i;
    for (i = 0; i < MAXB; i++) if (live[i].p == ptr) return live[i].n;
    return (size_t)-1;
}

/* Checks a returned string, then frees it. */
#define CHECK_OWNED(expr, want)                                                              \
    do {                                                                                     \
        char *got_ = (expr);                                                                 \
        size_t sz_;                                                                          \
        CHECK_MSG(got_ != NULL, "%s returned NULL", #expr);                                  \
        sz_ = block_size(got_);                                                              \
        CHECK_MSG(sz_ != (size_t)-1, "%s: result was not allocated with mem_alloc", #expr);  \
        CHECK_STR(got_, (want));                                                             \
        CHECK_MSG(sz_ == strlen(want) + 1, "%s: allocated %zu bytes, need exactly %zu", #expr, \
                  sz_, strlen(want) + 1);                                                    \
        mem_free(got_);                                                                      \
        CHECK_MSG(!alloc_err, "%s: %s", #expr, alloc_err);                                   \
    } while (0)

static void t_dup(void)
{
    CHECK_OWNED(str_dup("hi"), "hi");
    CHECK_OWNED(str_dup(""), "");
}
static void t_join(void)
{
    static const char *const p[] = {"a", "b", "c"};
    CHECK_OWNED(str_join(p, 3, ", "), "a, b, c");
}
static void t_repeat(void)
{
    CHECK_OWNED(str_repeat("ab", 3), "ababab");
    CHECK_OWNED(str_repeat("ab", 0), "");
}
static void t_join_edges(void)
{
    static const char *const p[] = {"one", "", "three"};
    CHECK_OWNED(str_join(p, 1, "-"), "one");
    CHECK_OWNED(str_join(NULL, 0, "-"), "");
    CHECK_OWNED(str_join(p, 3, "-"), "one--three");
    CHECK_OWNED(str_join(p, 3, ""), "onethree");
}
static void t_join_many(void)
{
    static const char *p[26];
    static char letters[26][2];
    int i;
    for (i = 0; i < 26; i++) {
        letters[i][0] = (char)('a' + i);
        letters[i][1] = '\0';
        p[i] = letters[i];
    }
    CHECK_OWNED(str_join(p, 26, "/"), "a/b/c/d/e/f/g/h/i/j/k/l/m/n/o/p/q/r/s/t/u/v/w/x/y/z");
}
static void t_repeat_edges(void)
{
    CHECK_OWNED(str_repeat("", 1000000), "");
    CHECK_OWNED(str_repeat("xyz", 1), "xyz");
}
static void t_repeat_overflow(void)
{
    char *r;
    int before;
    before = ncalls;
    r = str_repeat("abc", SIZE_MAX / 3 + 1);
    CHECK_MSG(r == NULL, "str_repeat must return NULL when the size overflows");
    CHECK_MSG(ncalls == before, "mem_alloc was called (with %zu) even though the size overflows", last_size);
    before = ncalls;
    r = str_repeat("a", SIZE_MAX);
    CHECK_MSG(r == NULL && ncalls == before, "len 1, times SIZE_MAX: the + 1 for the NUL overflows");
    r = str_repeat("ab", SIZE_MAX / 2);
    CHECK_MSG(r == NULL, "len 2, times SIZE_MAX / 2: len * times + 1 overflows");
}
static void t_independent(void)
{
    char *a = str_dup("first"), *b = str_dup("second");
    CHECK(a && b);
    CHECK_MSG(a != b, "two calls returned the same pointer (a static buffer?)");
    CHECK_STR(a, "first");
    CHECK_STR(b, "second");
    a[0] = 'F';
    CHECK_STR(b, "second");
    mem_free(a);
    mem_free(b);
    CHECK_MSG(!alloc_err, "%s", alloc_err);
}
static void t_fail(void)
{
    static const char *const p[] = {"x", "y"};
    fail_at = ncalls + 1;
    CHECK_MSG(str_dup("abc") == NULL, "str_dup must return NULL when mem_alloc fails");
    fail_at = ncalls + 1;
    CHECK_MSG(str_join(p, 2, "+") == NULL, "str_join must return NULL when mem_alloc fails");
    fail_at = ncalls + 1;
    CHECK_MSG(str_repeat("ab", 4) == NULL, "str_repeat must return NULL when mem_alloc fails");
    CHECK_MSG(nlive == 0, "%d block(s) leaked after failures", nlive);
}
static void t_one_call(void)
{
    static const char *const p[] = {"alpha", "beta", "gamma"};
    char *r;
    int before = ncalls;
    r = str_join(p, 3, " & ");
    CHECK_MSG(ncalls - before == 1, "str_join made %d mem_alloc calls, want exactly 1", ncalls - before);
    CHECK_STR(r, "alpha & beta & gamma");
    mem_free(r);
    CHECK_MSG(nlive == 0 && !alloc_err, "leak or bad free");
}

TESTS {
    VISIBLE("str_dup", t_dup),
    VISIBLE("str_join", t_join),
    VISIBLE("str_repeat", t_repeat),
    HIDDEN("str_join: one part, none, empty parts, empty separator", t_join_edges),
    HIDDEN("str_join of 26 parts", t_join_many),
    HIDDEN("str_repeat of an empty string a million times", t_repeat_edges),
    HIDDEN("str_repeat size overflow", t_repeat_overflow),
    HIDDEN("results are independent heap blocks", t_independent),
    HIDDEN("allocation failure returns NULL", t_fail),
    HIDDEN("exactly one allocation per result", t_one_call),
} END_TESTS
