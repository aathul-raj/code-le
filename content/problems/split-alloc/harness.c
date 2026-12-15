#include "test.h"
#include "problem.h"

/* ---- a checking allocator ---- */
#define MAXB 512
#define GUARD 8
static struct { unsigned char *p; size_t n; } live[MAXB];
static int nlive, ncalls, fail_at = -1;
static const char *alloc_err;

void *mem_alloc(size_t size)
{
    unsigned char *p;
    int i;
    ncalls++;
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

/* Checks that l owns exactly count + 1 live blocks with the right sizes and contents. */
static int list_is(const struct strlist *l, const char *const *want, size_t n)
{
    size_t i;
    if (l->count != n) { codele_fail(__LINE__, "count is %zu, want %zu", l->count, n); return 0; }
    if (block_size(l->items) != (n + 1) * sizeof(char *)) {
        codele_fail(__LINE__, "items should be a mem_alloc block of exactly %zu pointers", n + 1);
        return 0;
    }
    if (l->items[n] != NULL) { codele_fail(__LINE__, "items[count] must be NULL"); return 0; }
    for (i = 0; i < n; i++) {
        if (block_size(l->items[i]) != strlen(want[i]) + 1) {
            codele_fail(__LINE__, "items[%zu] should be its own mem_alloc block of %zu bytes", i,
                        strlen(want[i]) + 1);
            return 0;
        }
        if (strcmp(l->items[i], want[i]) != 0) {
            codele_fail(__LINE__, "items[%zu] is \"%s\", want \"%s\"", i, l->items[i], want[i]);
            return 0;
        }
    }
    return 1;
}

static int freed_cleanly(struct strlist *l)
{
    strlist_free(l);
    if (alloc_err) { codele_fail(__LINE__, "%s", alloc_err); return 0; }
    if (l->count != 0 || l->items != NULL) { codele_fail(__LINE__, "strlist_free must leave {0, NULL}"); return 0; }
    if (nlive != 0) { codele_fail(__LINE__, "%d block(s) still allocated after strlist_free", nlive); return 0; }
    return 1;
}

static void t_split(void)
{
    static const char *const w[] = {"a", "b", "c"};
    struct strlist l;
    CHECK_INT(strlist_split(&l, "a,b,c", ','), 0);
    if (!list_is(&l, w, 3)) return;
    if (!freed_cleanly(&l)) return;
}
static void t_append(void)
{
    static const char *const w[] = {"x", "y"};
    struct strlist l = {0, NULL};
    CHECK_INT(strlist_append(&l, "x"), 0);
    CHECK_INT(strlist_append(&l, "y"), 0);
    if (!list_is(&l, w, 2)) return;
    if (!freed_cleanly(&l)) return;
}
static void t_split_fail(void)
{
    struct strlist l = {0, NULL};
    fail_at = ncalls + 3;
    CHECK_INT(strlist_split(&l, "a,b,c", ','), -1);
    fail_at = -1;
    CHECK_MSG(nlive == 0, "%d block(s) leaked after the 3rd allocation failed", nlive);
    CHECK_MSG(l.count == 0 && l.items == NULL, "*out changed on failure");
}
static void t_split_empties(void)
{
    static const char *const w1[] = {"a", "", "b", ""}, *const w2[] = {""}, *const w3[] = {"", ""};
    struct strlist l;
    CHECK_INT(strlist_split(&l, "a,,b,", ','), 0);
    if (!list_is(&l, w1, 4) || !freed_cleanly(&l)) return;
    CHECK_INT(strlist_split(&l, "", ','), 0);
    if (!list_is(&l, w2, 1) || !freed_cleanly(&l)) return;
    CHECK_INT(strlist_split(&l, ":", ':'), 0);
    if (!list_is(&l, w3, 2) || !freed_cleanly(&l)) return;
}
static void t_split_nosep(void)
{
    static const char *const w[] = {"/usr/local/bin"};
    struct strlist l;
    CHECK_INT(strlist_split(&l, "/usr/local/bin", ','), 0);
    if (!list_is(&l, w, 1) || !freed_cleanly(&l)) return;
}
static void t_split_every_failure(void)
{
    static const char sentinel_items[1];
    int k, made = 0;
    for (k = 1; k <= 12; k++) {
        struct strlist l;
        int rc;
        l.count = 99;
        l.items = (char **)(void *)sentinel_items;
        fail_at = ncalls + k;
        rc = strlist_split(&l, "one,two,,four", ',');
        fail_at = -1;
        CHECK_MSG(!alloc_err, "%s", alloc_err);
        if (rc == 0) { made = 1; if (!freed_cleanly(&l)) return; break; }
        CHECK_MSG(rc == -1, "allocation %d failed: want -1, got %d", k, rc);
        CHECK_MSG(nlive == 0, "allocation %d failed: %d block(s) leaked", k, nlive);
        CHECK_MSG(l.count == 99 && l.items == (char **)(void *)sentinel_items,
                  "allocation %d failed: *out was modified", k);
    }
    CHECK_MSG(made, "strlist_split never succeeded");
}
static void t_append_every_failure(void)
{
    static const char *const w[] = {"p", "q", "r"};
    int k, done = 0;
    struct strlist l;
    CHECK_INT(strlist_split(&l, "p,q", ','), 0);
    for (k = 1; k <= 6; k++) {
        char **before = l.items;
        int rc;
        fail_at = ncalls + k;
        rc = strlist_append(&l, "r");
        fail_at = -1;
        CHECK_MSG(!alloc_err, "%s", alloc_err);
        if (rc == 0) { done = 1; break; }
        CHECK_MSG(rc == -1, "want -1 on failure");
        CHECK_MSG(nlive == 3, "allocation %d failed: %d live blocks, want the original 3", k, nlive);
        CHECK_MSG(l.items == before && l.count == 2, "allocation %d failed: the list was modified", k);
        CHECK_MSG(strcmp(l.items[0], "p") == 0 && strcmp(l.items[1], "q") == 0 && !l.items[2],
                  "allocation %d failed: the list's contents changed", k);
    }
    CHECK_MSG(done, "strlist_append never succeeded");
    if (!list_is(&l, w, 3) || !freed_cleanly(&l)) return;
}
static void t_append_from_empty_fails(void)
{
    struct strlist l = {0, NULL};
    fail_at = ncalls + 1;
    CHECK_INT(strlist_append(&l, "x"), -1);
    fail_at = ncalls + 2;
    CHECK_INT(strlist_append(&l, "x"), -1);
    fail_at = -1;
    CHECK_MSG(nlive == 0 && l.count == 0 && l.items == NULL, "failed append to an empty list left a trace");
}
static void t_many(void)
{
    static char buf[200];
    static const char *w[100];
    static char words[100][2];
    struct strlist l;
    int i;
    for (i = 0; i < 100; i++) {
        words[i][0] = (char)('A' + i % 26);
        words[i][1] = '\0';
        w[i] = words[i];
        buf[2 * i] = words[i][0];
        buf[2 * i + 1] = ';';
    }
    buf[199] = '\0';
    CHECK_INT(strlist_split(&l, buf, ';'), 0);
    if (!list_is(&l, w, 100) || !freed_cleanly(&l)) return;
}
static void t_free_empty(void)
{
    struct strlist l = {0, NULL};
    strlist_free(&l);
    CHECK_MSG(l.count == 0 && l.items == NULL && !alloc_err && nlive == 0, "freeing {0, NULL} must do nothing");
}

TESTS {
    VISIBLE("split and free", t_split),
    VISIBLE("append to an empty list", t_append),
    VISIBLE("split when the 3rd allocation fails", t_split_fail),
    HIDDEN("empty pieces", t_split_empties),
    HIDDEN("no separator", t_split_nosep),
    HIDDEN("split with every allocation failing in turn", t_split_every_failure),
    HIDDEN("append with every allocation failing in turn", t_append_every_failure),
    HIDDEN("failed append to an empty list", t_append_from_empty_fails),
    HIDDEN("100 pieces", t_many),
    HIDDEN("free an empty list", t_free_empty),
} END_TESTS
