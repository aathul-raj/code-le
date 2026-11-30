#include <limits.h>
#include "test.h"
#include "problem.h"

#define MAXN 500000
#define GUARD 4
#define CANARY 0x5a5a5a5a

/* Heap storage with guard items on both sides; on the heap (not static) to
   keep the wasm build fast. */
static struct pq_item *area, *items;
static struct pq Q;

static void setup(size_t cap)
{
    size_t i;
    if (!area) {
        area = malloc((MAXN + 2 * GUARD) * sizeof *area);
        items = area + GUARD;
    }
    for (i = 0; i < cap + 2 * GUARD; i++) area[i].prio = area[i].value = CANARY;
}

static int guards_ok(size_t cap)
{
    size_t i;
    for (i = 0; i < GUARD; i++) {
        if (area[i].prio != CANARY || area[i].value != CANARY) return 0;
        if (items[cap + i].prio != CANARY || items[cap + i].value != CANARY) return 0;
    }
    return 1;
}

/* Returns the index of the first child that is smaller than its parent, or 0. */
static size_t heap_violation(const struct pq *q)
{
    size_t i;
    for (i = 1; i < q->len; i++)
        if (q->a[(i - 1) / 2].prio > q->a[i].prio) return i;
    return 0;
}

#define CHECK_HEAP()                                                          \
    do {                                                                      \
        size_t v_ = heap_violation(&Q);                                       \
        CHECK_MSG(v_ == 0, "heap property broken: a[%zu].prio = %d < parent a[%zu].prio = %d", \
                  v_, (int)Q.a[v_].prio, (v_ - 1) / 2, (int)Q.a[(v_ - 1) / 2].prio); \
    } while (0)

#define POP_EXPECT(p, v)                                                      \
    do {                                                                      \
        struct pq_item it_ = {-1, -1};                                        \
        CHECK_MSG(pq_pop(&Q, &it_), "pq_pop returned false, expected (%d,%d)", (int)(p), (int)(v)); \
        CHECK_MSG(it_.prio == (p) && it_.value == (v), "popped (%d,%d), want (%d,%d)", \
                  (int)it_.prio, (int)it_.value, (int)(p), (int)(v));         \
        CHECK_HEAP();                                                         \
    } while (0)

static void t_example(void)
{
    static const struct pq_item in[] = {{5, 50}, {3, 30}, {8, 80}, {1, 10}};
    struct pq_item it;
    (void)codele_quote;
    setup(8);
    memcpy(items, in, sizeof in);
    pq_heapify(&Q, items, 4, 8);
    CHECK(Q.a == items && Q.len == 4 && Q.cap == 8);
    CHECK_HEAP();
    CHECK(items[0].prio == 1 && items[0].value == 10);
    POP_EXPECT(1, 10);
    CHECK(pq_push(&Q, 2, 20));
    CHECK_HEAP();
    POP_EXPECT(2, 20); POP_EXPECT(3, 30); POP_EXPECT(5, 50); POP_EXPECT(8, 80);
    CHECK(!pq_pop(&Q, &it));
    CHECK_MSG(guards_ok(8), "wrote outside the array");
}

static void t_push_pop_sorted(void)
{
    static const int32_t p[] = {9, 4, 7, 1, 8, 2, 6, 3, 5, 0};
    size_t i;
    setup(16);
    pq_heapify(&Q, items, 0, 16);
    for (i = 0; i < 10; i++) { CHECK(pq_push(&Q, p[i], 100 + p[i])); CHECK_HEAP(); }
    for (i = 0; i < 10; i++) POP_EXPECT((int32_t)i, 100 + (int32_t)i);
    CHECK_MSG(guards_ok(16), "wrote outside the array");
}

static void t_peek(void)
{
    struct pq_item it = {77, 77};
    setup(4);
    pq_heapify(&Q, items, 0, 4);
    CHECK(!pq_peek(&Q, &it));
    CHECK(!pq_pop(&Q, &it));
    CHECK_MSG(it.prio == 77 && it.value == 77, "empty peek/pop must not touch *out");
    CHECK(pq_push(&Q, 3, 1));
    CHECK(pq_push(&Q, -2, 2));
    CHECK(pq_peek(&Q, &it) && it.prio == -2 && it.value == 2);
    CHECK(pq_peek(&Q, &it) && it.prio == -2 && it.value == 2);
    CHECK_INT(Q.len, 2);
}

static void t_full(void)
{
    struct pq_item it;
    setup(3);
    pq_heapify(&Q, items, 0, 3);
    CHECK(pq_push(&Q, 1, 1));
    CHECK(pq_push(&Q, 2, 2));
    CHECK(pq_push(&Q, 0, 0));
    CHECK_MSG(!pq_push(&Q, -1, -1), "push into a full heap must fail");
    CHECK_INT(Q.len, 3);
    CHECK_MSG(guards_ok(3), "wrote past cap");
    CHECK(pq_peek(&Q, &it) && it.prio == 0);
    POP_EXPECT(0, 0);
    CHECK(pq_push(&Q, -1, -1));
    POP_EXPECT(-1, -1);
}

static void t_heapify_tiny(void)
{
    struct pq_item it;
    setup(2);
    pq_heapify(&Q, items, 0, 0);
    CHECK_INT(Q.len, 0);
    CHECK(!pq_pop(&Q, &it));
    CHECK_MSG(!pq_push(&Q, 1, 1), "cap 0: push must fail");
    CHECK_MSG(guards_ok(0), "wrote into a zero-capacity heap");

    setup(1);
    items[0].prio = 42; items[0].value = 4;
    pq_heapify(&Q, items, 1, 1);
    CHECK_HEAP();
    POP_EXPECT(42, 4);

    setup(2);
    items[0].prio = 9; items[0].value = 1;
    items[1].prio = 3; items[1].value = 2;
    pq_heapify(&Q, items, 2, 2);
    CHECK_HEAP();
    POP_EXPECT(3, 2); POP_EXPECT(9, 1);
}

static void t_extremes(void)
{
    static const int32_t p[] = {INT32_MAX, 0, INT32_MIN, -1, INT32_MAX - 1, INT32_MIN + 1, 1};
    size_t i;
    setup(8);
    for (i = 0; i < 7; i++) { items[i].prio = p[i]; items[i].value = (int32_t)i; }
    pq_heapify(&Q, items, 7, 8);
    CHECK_HEAP();
    POP_EXPECT(INT32_MIN, 2);
    POP_EXPECT(INT32_MIN + 1, 5);
    POP_EXPECT(-1, 3);
    POP_EXPECT(0, 1);
    CHECK(pq_push(&Q, INT32_MIN, 9));
    POP_EXPECT(INT32_MIN, 9);
    POP_EXPECT(1, 6);
    POP_EXPECT(INT32_MAX - 1, 4);
    POP_EXPECT(INT32_MAX, 0);
}

static uint32_t rng = 555;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static void t_heapify_descending(void)
{
    /* Reverse-sorted input: every internal node has to move. */
    size_t i, n = 1000;
    setup(n);
    for (i = 0; i < n; i++) { items[i].prio = (int32_t)(n - i); items[i].value = (int32_t)i; }
    pq_heapify(&Q, items, n, n);
    CHECK_HEAP();
    for (i = 1; i <= n; i++) POP_EXPECT((int32_t)i, (int32_t)(n - i));
}

static void t_heapify_random(void)
{
    size_t i, n = 1023;
    int32_t last = INT32_MIN;
    setup(n + 5);
    for (i = 0; i < n; i++) { items[i].prio = (int32_t)(rnd() % 200) - 100; items[i].value = (int32_t)i; }
    pq_heapify(&Q, items, n, n + 5);
    CHECK_HEAP();
    for (i = 0; i < n; i++) {
        struct pq_item it;
        CHECK(pq_pop(&Q, &it));
        CHECK_MSG(it.prio >= last, "pop %zu gave prio %d after %d", i, (int)it.prio, (int)last);
        last = it.prio;
    }
    CHECK_MSG(guards_ok(n + 5), "wrote outside the array");
}

/* Mixed operations checked against a brute-force multiset. */
static struct pq_item ref[2000];
static size_t nref;

static void t_mixed(void)
{
    size_t k, i;
    setup(2000);
    for (i = 0; i < 300; i++) {
        items[i].prio = (int32_t)(rnd() % 50); items[i].value = (int32_t)i;
        ref[i] = items[i];
    }
    nref = 300;
    pq_heapify(&Q, items, 300, 2000);
    CHECK_HEAP();
    for (k = 0; k < 6000; k++) {
        if (rnd() % 3 != 0 && nref < 2000) {
            int32_t p = (int32_t)(rnd() % 50), v = (int32_t)(1000 + k);
            CHECK(pq_push(&Q, p, v));
            ref[nref].prio = p; ref[nref].value = v; nref++;
        } else {
            struct pq_item it;
            size_t j, at = nref;
            int32_t mn = INT32_MAX;
            bool ok = pq_pop(&Q, &it);
            CHECK_MSG(ok == (nref > 0), "pq_pop returned %d with %zu items", ok, nref);
            if (!ok) continue;
            for (j = 0; j < nref; j++) if (ref[j].prio < mn) mn = ref[j].prio;
            for (j = 0; j < nref; j++) if (ref[j].prio == it.prio && ref[j].value == it.value) at = j;
            CHECK_MSG(at < nref, "popped (%d,%d), which is not in the queue", (int)it.prio, (int)it.value);
            CHECK_MSG(it.prio == mn, "popped prio %d, but the minimum is %d", (int)it.prio, (int)mn);
            ref[at] = ref[--nref];
        }
        CHECK_INT(Q.len, nref);
        if (k % 64 == 0) CHECK_HEAP();
    }
    CHECK_HEAP();
    CHECK_MSG(guards_ok(2000), "wrote outside the array");
}

static void t_big(void)
{
    size_t i, n = MAXN;
    int32_t last = INT32_MIN;
    setup(n);
    for (i = 0; i < n; i++) { items[i].prio = (int32_t)(rnd() * 2654435761u); items[i].value = 0; }
    pq_heapify(&Q, items, n, n);
    CHECK_HEAP();
    for (i = 0; i < n; i++) {
        struct pq_item it;
        CHECK(pq_pop(&Q, &it));
        CHECK_MSG(it.prio >= last, "pop %zu out of order", i);
        last = it.prio;
    }
}

TESTS {
    VISIBLE("statement example", t_example),
    VISIBLE("push 10 then pop in order", t_push_pop_sorted),
    VISIBLE("peek and pop on empty, peek keeps the item", t_peek),
    HIDDEN("push into a full heap", t_full),
    HIDDEN("heapify with n = 0, 1, 2", t_heapify_tiny),
    HIDDEN("INT32_MIN and INT32_MAX priorities", t_extremes),
    HIDDEN("heapify reverse-sorted input", t_heapify_descending),
    HIDDEN("heapify 1023 random items with duplicates", t_heapify_random),
    HIDDEN("6000 mixed pushes and pops", t_mixed),
    HIDDEN("heapify and drain 500000 items", t_big),
} END_TESTS
