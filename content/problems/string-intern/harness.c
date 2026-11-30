#include "test.h"
#include "problem.h"

#define CANARY 0x7e
#define GUARD 32
static char region[GUARD + 65536 + GUARD];
static char *const pool = region + GUARD;
static size_t pool_size;

static int setup(InternTable *t, size_t cap)
{
    memset(region, CANARY, sizeof region);
    pool_size = cap;
    return intern_init(t, pool, cap);
}

static int guards_ok(void)
{
    size_t i;
    for (i = 0; i < sizeof region; i++) {
        if (i >= GUARD && i < GUARD + pool_size) continue;
        if ((unsigned char)region[i] != CANARY) return 0;
    }
    return 1;
}

static uint32_t ref_hash(const char *s)
{
    uint32_t h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

/* Every stored pointer must be reachable from its home slot without
   crossing an empty slot, and count must match the occupied slots. */
static int table_ok(const InternTable *t, int line)
{
    size_t i, used = 0;
    for (i = 0; i < t->cap; i++) {
        size_t j;
        if (!t->slots[i]) continue;
        used++;
        if (t->slots[i] < pool || t->slots[i] >= pool + t->pool_used) {
            codele_fail(line, "slot %u points outside the used pool", (unsigned)i);
            return 0;
        }
        for (j = ref_hash(t->slots[i]) & (t->cap - 1); j != i; j = (j + 1) & (t->cap - 1)) {
            if (!t->slots[j]) {
                codele_fail(line, "\"%.40s\" in slot %u is unreachable: empty slot %u lies between it and its home",
                            t->slots[i], (unsigned)i, (unsigned)j);
                return 0;
            }
        }
    }
    if (used != t->count) {
        codele_fail(line, "count is %u but %u slots are occupied", (unsigned)t->count, (unsigned)used);
        return 0;
    }
    return 1;
}
#define TABLE_OK(t) do { if (!table_ok(t, __LINE__)) return; } while (0)

static void t_fnv(void)
{
    CHECK_UINT(fnv1a(""), 0x811c9dc5u);
    CHECK_UINT(fnv1a("a"), 0xe40c292cu);
    CHECK_UINT(fnv1a("foobar"), 0xbf9cf968u);
    CHECK_UINT(fnv1a("hello"), 0x4f9f2cabu);
}

static void t_fnv_high_bytes(void)
{
    CHECK_UINT(fnv1a("\xff"), ref_hash("\xff"));
    CHECK_UINT(fnv1a("caf\xc3\xa9"), ref_hash("caf\xc3\xa9"));
    CHECK_UINT(fnv1a("\x80\x81\xfe"), ref_hash("\x80\x81\xfe"));
}

static void t_example(void)
{
    InternTable t;
    char buf[] = "cat";
    const char *p, *q;
    CHECK(setup(&t, 64) == 0);
    p = intern(&t, "cat");
    CHECK(p == pool);
    CHECK_UINT(t.pool_used, 4);
    q = intern(&t, "dog");
    CHECK(q == pool + 4);
    CHECK_UINT(t.pool_used, 8);
    CHECK_MSG(intern(&t, buf) == p, "equal strings must give the same pointer");
    CHECK_STR(p, "cat");
    CHECK(intern_lookup(&t, "cow") == NULL);
    CHECK(intern_lookup(&t, "dog") == q);
    CHECK_UINT(t.count, 2);
    TABLE_OK(&t);
    intern_free(&t);
}

static void t_copies(void)
{
    InternTable t;
    char buf[16];
    const char *p;
    setup(&t, 64);
    strcpy(buf, "mutable");
    p = intern(&t, buf);
    CHECK_MSG(p != buf, "intern must store a copy in the pool");
    strcpy(buf, "changed");
    CHECK_STR(p, "mutable");
    CHECK(intern_lookup(&t, "mutable") == p);
    CHECK(intern_lookup(&t, "changed") == NULL);
    intern_free(&t);
}

static void t_growth_threshold(void)
{
    InternTable t;
    char name[8];
    int i;
    setup(&t, 1024);
    for (i = 0; i < 5; i++) {
        name[0] = (char)('a' + i); name[1] = 0;
        intern(&t, name);
    }
    CHECK_MSG(t.cap == 8, "after 5 strings cap is %u, want 8", (unsigned)t.cap);
    intern(&t, "f");
    CHECK_MSG(t.cap == 16, "6th string: cap is %u, want 16", (unsigned)t.cap);
    TABLE_OK(&t);
    for (i = 6; i < 11; i++) { name[0] = (char)('a' + i); name[1] = 0; intern(&t, name); }
    CHECK_MSG(t.cap == 16, "after 11 strings cap is %u, want 16", (unsigned)t.cap);
    intern(&t, "l");
    CHECK_MSG(t.cap == 32, "12th string: cap is %u, want 32", (unsigned)t.cap);
    CHECK_UINT(t.count, 12);
    TABLE_OK(&t);
    intern(&t, "a");
    CHECK_UINT(t.count, 12);
    intern_free(&t);
}

static void t_stable(void)
{
    InternTable t;
    static const char *first[40];
    char name[16];
    int i;
    setup(&t, 4096);
    for (i = 0; i < 40; i++) {
        snprintf(name, sizeof name, "key%d", i);
        first[i] = intern(&t, name);
        CHECK(first[i] != NULL);
    }
    TABLE_OK(&t);
    for (i = 0; i < 40; i++) {
        snprintf(name, sizeof name, "key%d", i);
        CHECK_MSG(intern(&t, name) == first[i], "\"%s\" changed pointer after the table grew", name);
        CHECK_MSG(intern_lookup(&t, name) == first[i], "lookup of \"%s\" failed after growth", name);
    }
    CHECK_UINT(t.count, 40);
    intern_free(&t);
}

static void t_pool_full(void)
{
    InternTable t;
    const char *a;
    setup(&t, 10);
    a = intern(&t, "abcd");          /* 5 bytes */
    CHECK(intern(&t, "wxyz") == pool + 5);   /* 5 more: exactly full */
    CHECK_UINT(t.pool_used, 10);
    CHECK_MSG(intern(&t, "q") == NULL, "pool is full, new strings must fail");
    CHECK_MSG(intern(&t, "abcd") == a, "an existing string must be returned even when the pool is full");
    CHECK_UINT(t.count, 2);
    CHECK(guards_ok());
    intern_free(&t);
}

static void t_pool_fail_no_change(void)
{
    InternTable t;
    char name[4];
    int i;
    setup(&t, 10);
    for (i = 0; i < 5; i++) { name[0] = (char)('a' + i); name[1] = 0; intern(&t, name); }
    CHECK_UINT(t.pool_used, 10);
    CHECK_MSG(intern(&t, "z") == NULL, "string does not fit");
    CHECK_MSG(t.cap == 8, "a failed intern must not grow the table (cap %u)", (unsigned)t.cap);
    CHECK_UINT(t.count, 5);
    CHECK_UINT(t.pool_used, 10);
    CHECK(intern_lookup(&t, "z") == NULL);
    CHECK(guards_ok());
    TABLE_OK(&t);
    intern_free(&t);
}

static void t_one_short(void)
{
    InternTable t;
    setup(&t, 6);
    CHECK_MSG(intern(&t, "abcdef") == NULL, "needs 7 bytes, pool has 6");
    CHECK_UINT(t.pool_used, 0);
    CHECK(intern(&t, "abcde") == pool);
    CHECK(guards_ok());
    intern_free(&t);
}

static void t_empty_string(void)
{
    InternTable t;
    const char *e;
    setup(&t, 16);
    e = intern(&t, "");
    CHECK(e == pool);
    CHECK_UINT(t.pool_used, 1);
    CHECK_STR(e, "");
    CHECK(intern(&t, "") == e);
    CHECK(intern_lookup(&t, "") == e);
    CHECK(intern(&t, "x") == pool + 1);
    intern_free(&t);
}

static void t_prefixes(void)
{
    InternTable t;
    const char *a, *ab, *abc;
    setup(&t, 64);
    abc = intern(&t, "abc");
    ab = intern(&t, "ab");
    a = intern(&t, "a");
    CHECK(a && ab && abc && a != ab && ab != abc);
    CHECK(intern_lookup(&t, "ab") == ab);
    CHECK(intern_lookup(&t, "abcd") == NULL);
    CHECK_UINT(t.count, 3);
    intern_free(&t);
}

static void t_free(void)
{
    InternTable t;
    setup(&t, 64);
    intern(&t, "x");
    intern_free(&t);
    CHECK(t.slots == NULL);
    CHECK_UINT(t.cap, 0);
    CHECK_UINT(t.count, 0);
    CHECK_STR(pool, "x");
}

static void t_many(void)
{
    static const char *ptrs[3000];
    InternTable t;
    char name[24];
    int i, round;
    setup(&t, 65536);
    for (round = 0; round < 2; round++) {
        for (i = 0; i < 3000; i++) {
            const char *p;
            snprintf(name, sizeof name, "%x-%d", (unsigned)(i * 2654435761u), i % 7);
            p = intern(&t, name);
            CHECK_MSG(p != NULL, "intern failed at %d", i);
            if (round == 0) ptrs[i] = p;
            else CHECK_MSG(p == ptrs[i], "string %d interned twice", i);
        }
    }
    CHECK_UINT(t.count, 3000);
    CHECK_UINT(t.cap, 8192);
    CHECK_MSG(t.count * 10 <= t.cap * 7, "load factor above 70%%");
    TABLE_OK(&t);
    CHECK(guards_ok());
    intern_free(&t);
}

TESTS {
    VISIBLE("fnv1a test vectors", t_fnv),
    VISIBLE("example from the statement", t_example),
    VISIBLE("intern stores a copy", t_copies),
    HIDDEN("fnv1a treats bytes as unsigned", t_fnv_high_bytes),
    HIDDEN("grows exactly when load would exceed 70%", t_growth_threshold),
    HIDDEN("pointers stay stable across growth", t_stable),
    HIDDEN("existing string found even when the pool is full", t_pool_full),
    HIDDEN("failed intern changes nothing (no growth)", t_pool_fail_no_change),
    HIDDEN("string one byte too long for the pool", t_one_short),
    HIDDEN("the empty string", t_empty_string),
    HIDDEN("prefixes are different strings", t_prefixes),
    HIDDEN("intern_free resets the table", t_free),
    HIDDEN("3000 strings interned twice", t_many),
} END_TESTS
