#include "test.h"
#include "problem.h"

/* A strict test allocator. Every block carries a 16-byte header with its
   size and a magic word. realloc always moves the block, poisons the old
   one, and can be told to fail. */
#define HDR 16
#define MAGIC 0x600dcafeu
#define DEAD 0xdeadbeefu

struct stats {
    int calls;      /* realloc_fn calls */
    int frees;
    int live;       /* blocks currently allocated */
    int fail_on;    /* fail the Nth realloc_fn call (1-based), 0 = never */
    int fail_all;
    int bad;        /* calls with a wrong ctx or a pointer we never handed out */
    size_t last_size;
    void *last_ptr;
};
static struct stats st;

static unsigned char *hdr(void *p) { return (unsigned char *)p - HDR; }
static int ours(void *p)
{
    uint32_t m;
    memcpy(&m, hdr(p) + sizeof(size_t), sizeof m);
    return m == MAGIC;
}

static void *t_realloc(void *ctx, void *ptr, size_t size)
{
    unsigned char *nb;
    size_t old = 0;
    uint32_t m = MAGIC;
    st.calls++;
    st.last_size = size;
    st.last_ptr = ptr;
    if (ctx != &st) st.bad++;
    if (ptr && !ours(ptr)) { st.bad++; return NULL; }
    if (st.fail_all || st.calls == st.fail_on) return NULL;
    if (size > (1u << 24)) return NULL;
    nb = malloc(HDR + size);
    if (!nb) return NULL;
    memset(nb + HDR, 0xab, size);
    memcpy(nb, &size, sizeof size);
    memcpy(nb + sizeof(size_t), &m, sizeof m);
    if (ptr) {
        memcpy(&old, hdr(ptr), sizeof old);
        memcpy(nb + HDR, ptr, old < size ? old : size);
        m = DEAD;
        memcpy(hdr(ptr) + sizeof(size_t), &m, sizeof m);
        memset(ptr, 0xdd, old);
        free(hdr(ptr));
    } else {
        st.live++;
    }
    return nb + HDR;
}

static void t_free(void *ctx, void *ptr)
{
    uint32_t m = DEAD;
    size_t n;
    st.frees++;
    if (ctx != &st) st.bad++;
    if (!ptr || !ours(ptr)) { st.bad++; return; }
    memcpy(&n, hdr(ptr), sizeof n);
    memcpy(hdr(ptr) + sizeof(size_t), &m, sizeof m);
    memset(ptr, 0xdd, n);
    free(hdr(ptr));
    st.live--;
}

static const Allocator A = { t_realloc, t_free, &st };

static int contents(const IntVec *v, const int *want, size_t n, int line)
{
    size_t i;
    if (v->len != n) { codele_fail(line, "len is %u, want %u", (unsigned)v->len, (unsigned)n); return 0; }
    for (i = 0; i < n; i++)
        if (v->data[i] != want[i]) {
            codele_fail(line, "data[%u] = %d, want %d", (unsigned)i, v->data[i], want[i]);
            return 0;
        }
    return 1;
}
#define EXPECT(v, ...) do { static const int w_[] = {__VA_ARGS__}; \
    if (!contents(v, w_, sizeof w_ / sizeof w_[0], __LINE__)) return; } while (0)

static void t_example(void)
{
    IntVec v;
    int x = 0;
    (void)codele_quote;
    vec_init(&v, &A);
    CHECK(v.data == NULL && v.len == 0 && v.cap == 0 && v.alloc == &A);
    CHECK_INT(st.calls, 0);
    CHECK_INT(vec_push(&v, 10), 0);
    CHECK_UINT(v.cap, 4);
    CHECK_MSG(st.last_size == 4 * sizeof(int) && st.last_ptr == NULL, "first growth: realloc_fn(ctx, NULL, 16)");
    vec_push(&v, 20); vec_push(&v, 30);
    CHECK_INT(vec_insert_at(&v, 0, 5), 0);
    EXPECT(&v, 5, 10, 20, 30);
    CHECK_INT(st.calls, 1);
    CHECK_INT(vec_push(&v, 40), 0);
    CHECK_UINT(v.cap, 8);
    CHECK_UINT(st.last_size, 8 * sizeof(int));
    CHECK_INT(vec_remove_at(&v, 1, &x), 0);
    CHECK_INT(x, 10);
    EXPECT(&v, 5, 20, 30, 40);
    CHECK_INT(vec_insert_at(&v, 9, 1), -1);
    CHECK_INT(vec_pop(&v, &x), 0);
    CHECK_INT(x, 40);
    EXPECT(&v, 5, 20, 30);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_push_pop(void)
{
    IntVec v;
    int i, x;
    vec_init(&v, &A);
    for (i = 0; i < 10; i++) CHECK_INT(vec_push(&v, i * i), 0);
    CHECK_UINT(v.len, 10);
    CHECK_UINT(v.cap, 16);
    for (i = 9; i >= 0; i--) {
        CHECK_INT(vec_pop(&v, &x), 0);
        CHECK_INT(x, i * i);
    }
    CHECK_UINT(v.cap, 16);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_insert_remove(void)
{
    IntVec v;
    int x;
    vec_init(&v, &A);
    CHECK_INT(vec_insert_at(&v, 0, 2), 0);
    CHECK_INT(vec_insert_at(&v, 1, 4), 0);    /* i == len appends */
    CHECK_INT(vec_insert_at(&v, 1, 3), 0);
    CHECK_INT(vec_insert_at(&v, 0, 1), 0);
    EXPECT(&v, 1, 2, 3, 4);
    CHECK_INT(vec_remove_at(&v, 3, &x), 0);
    CHECK_INT(x, 4);
    CHECK_INT(vec_remove_at(&v, 0, &x), 0);
    CHECK_INT(x, 1);
    EXPECT(&v, 2, 3);
    vec_free(&v);
}

static void t_fail_push(void)
{
    IntVec v;
    int i, *old;
    vec_init(&v, &A);
    for (i = 0; i < 8; i++) vec_push(&v, 100 + i);
    old = v.data;
    st.fail_all = 1;
    CHECK_MSG(vec_push(&v, 999) == -1, "push must fail when realloc_fn fails");
    CHECK_MSG(v.data == old, "data pointer changed after a failed realloc (was %p, now %p)", (void *)old, (void *)v.data);
    CHECK_UINT(v.cap, 8);
    EXPECT(&v, 100, 101, 102, 103, 104, 105, 106, 107);
    CHECK_INT(st.live, 1);
    st.fail_all = 0;
    CHECK_INT(vec_push(&v, 108), 0);
    CHECK_UINT(v.cap, 16);
    EXPECT(&v, 100, 101, 102, 103, 104, 105, 106, 107, 108);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_fail_first(void)
{
    IntVec v;
    int x = 77;
    vec_init(&v, &A);
    st.fail_on = 1;
    CHECK_INT(vec_push(&v, 1), -1);
    CHECK(v.data == NULL && v.cap == 0 && v.len == 0);
    CHECK_INT(vec_pop(&v, &x), -1);
    CHECK_INT(x, 77);
    CHECK_INT(vec_push(&v, 1), 0);
    EXPECT(&v, 1);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_fail_insert(void)
{
    IntVec v;
    int i;
    vec_init(&v, &A);
    for (i = 0; i < 4; i++) vec_push(&v, i);
    st.fail_all = 1;
    CHECK_INT(vec_insert_at(&v, 1, 50), -1);
    EXPECT(&v, 0, 1, 2, 3);
    CHECK_UINT(v.cap, 4);
    st.fail_all = 0;
    CHECK_INT(vec_insert_at(&v, 1, 50), 0);
    EXPECT(&v, 0, 50, 1, 2, 3);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_overflow(void)
{
    IntVec v;
    static int dummy[4];
    vec_init(&v, &A);
    v.data = dummy;
    v.cap = v.len = SIZE_MAX / 8 + 1;   /* 2 * cap * sizeof(int) wraps */
    CHECK_MSG(vec_push(&v, 1) == -1, "push must refuse a capacity that overflows size_t");
    CHECK_MSG(st.calls == 0, "realloc_fn was called with a size that wrapped around (%u bytes)", (unsigned)st.last_size);
    CHECK(v.data == dummy && v.cap == SIZE_MAX / 8 + 1);
    CHECK_INT(vec_insert_at(&v, 0, 1), -1);
    CHECK_INT(st.calls, 0);
}

static void t_uses_allocator(void)
{
    IntVec v;
    int i;
    vec_init(&v, &A);
    for (i = 0; i < 100; i++) vec_push(&v, i);
    CHECK_MSG(st.calls == 6, "expected 6 realloc_fn calls (4, 8, 16, 32, 64, 128), got %d", st.calls);
    CHECK_MSG(st.bad == 0, "allocator called with the wrong ctx or a foreign pointer");
    CHECK_INT(st.live, 1);
    vec_free(&v);
    CHECK_INT(st.frees, 1);
    CHECK_INT(st.live, 0);
    CHECK(v.data == NULL && v.len == 0 && v.cap == 0);
    vec_free(&v);
    CHECK_MSG(st.frees == 1, "vec_free on an empty vector must not call free_fn");
}

static void t_reuse(void)
{
    IntVec v;
    vec_init(&v, &A);
    vec_push(&v, 1);
    vec_free(&v);
    CHECK_INT(vec_push(&v, 2), 0);
    EXPECT(&v, 2);
    CHECK_UINT(v.cap, 4);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_bad_index(void)
{
    IntVec v;
    int x = 5;
    vec_init(&v, &A);
    CHECK_INT(vec_remove_at(&v, 0, &x), -1);
    CHECK_INT(vec_insert_at(&v, 1, 9), -1);
    CHECK_INT(st.calls, 0);
    vec_push(&v, 1); vec_push(&v, 2);
    CHECK_INT(vec_remove_at(&v, 2, &x), -1);
    CHECK_INT(vec_remove_at(&v, SIZE_MAX, &x), -1);
    CHECK_INT(vec_insert_at(&v, 3, 9), -1);
    CHECK_INT(vec_insert_at(&v, SIZE_MAX, 9), -1);
    CHECK_INT(x, 5);
    EXPECT(&v, 1, 2);
    CHECK_INT(vec_remove_at(&v, 0, NULL), 0);
    EXPECT(&v, 2);
    vec_free(&v);
}

static void t_insert_full(void)
{
    IntVec v;
    int i;
    vec_init(&v, &A);
    for (i = 0; i < 4; i++) vec_push(&v, i + 1);
    CHECK_INT(vec_insert_at(&v, 2, 99), 0);   /* insert into a full vector */
    EXPECT(&v, 1, 2, 99, 3, 4);
    CHECK_UINT(v.cap, 8);
    vec_free(&v);
    CHECK_INT(st.live, 0);
}

static void t_random(void)
{
    static int model[3000];
    size_t mn = 0;
    IntVec v;
    uint32_t s = 2024;
    int step;
    vec_init(&v, &A);
    for (step = 0; step < 4000; step++) {
        int op, x, got = 0, r;
        size_t i;
        s = s * 1103515245u + 12345u;
        op = (int)((s >> 16) % 6);
        x = (int)(s >> 3);
        st.fail_on = (s & 0x1f) == 0 ? st.calls + 1 : 0;   /* fail ~3% of growths */
        i = mn ? (s >> 5) % (mn + 1) : 0;
        if (op <= 1 && mn < 3000) {
            int will_grow = v.len == v.cap, fails = will_grow && st.fail_on;
            r = vec_push(&v, x);
            CHECK_MSG(r == (fails ? -1 : 0), "step %d: push returned %d", step, r);
            if (!fails) model[mn++] = x;
        } else if (op == 2 && mn < 3000) {
            int fails = v.len == v.cap && st.fail_on;
            r = vec_insert_at(&v, i, x);
            CHECK_MSG(r == (fails ? -1 : 0), "step %d: insert_at returned %d", step, r);
            if (!fails) { memmove(model + i + 1, model + i, (mn - i) * sizeof(int)); model[i] = x; mn++; }
        } else if (op == 3) {
            r = vec_pop(&v, &got);
            CHECK_INT(r, mn ? 0 : -1);
            if (mn) { CHECK_INT(got, model[mn - 1]); mn--; }
        } else if (op == 4 && mn) {
            i = (s >> 5) % mn;
            CHECK_INT(vec_remove_at(&v, i, &got), 0);
            CHECK_INT(got, model[i]);
            memmove(model + i, model + i + 1, (mn - i - 1) * sizeof(int));
            mn--;
        }
        st.fail_on = 0;
        if (!contents(&v, model, mn, __LINE__)) return;
        CHECK_MSG(st.live == (v.data != NULL), "step %d: %d live blocks", step, st.live);
    }
    vec_free(&v);
    CHECK_INT(st.live, 0);
    CHECK_INT(st.bad, 0);
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("push then pop everything", t_push_pop),
    VISIBLE("insert and remove at positions", t_insert_remove),
    HIDDEN("failed realloc keeps the old data", t_fail_push),
    HIDDEN("failed first allocation", t_fail_first),
    HIDDEN("failed insert_at leaves order intact", t_fail_insert),
    HIDDEN("capacity overflow refused without calling realloc_fn", t_overflow),
    HIDDEN("growth sequence, ctx, and no leaks", t_uses_allocator),
    HIDDEN("vector reusable after vec_free", t_reuse),
    HIDDEN("out-of-range indices and empty pops", t_bad_index),
    HIDDEN("insert into a full vector", t_insert_full),
    HIDDEN("random operations with injected failures", t_random),
} END_TESTS
