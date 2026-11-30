#include "test.h"
#include "problem.h"

#define MAXI 64
static struct item items[MAXI];

static struct item *mk(int i, int value)
{
    items[i].key = i;
    items[i].value = value;
    items[i].link.prev = items[i].link.next = NULL;
    return &items[i];
}

static int key_of(const struct list_node *n)
{
    size_t i;
    for (i = 0; i < MAXI; i++) if (&items[i].link == n) return (int)i;
    return -1;
}

/* Checks that head's list holds exactly the item keys in want[0..n),
   walking forwards and backwards and checking every back-link. */
static int expect(const struct list_node *head, const int *want, size_t n, int line)
{
    const struct list_node *p = head;
    size_t i;
    for (i = 0; i <= n; i++) {
        const struct list_node *q = p->next;
        if (!q) { codele_fail(line, "NULL next pointer at position %u", (unsigned)i); return 0; }
        if (q->prev != p) { codele_fail(line, "broken prev link at position %u", (unsigned)i); return 0; }
        if (i == n) {
            if (q != head) { codele_fail(line, "list longer than %u elements", (unsigned)n); return 0; }
            break;
        }
        if (q == head) { codele_fail(line, "list has %u elements, want %u", (unsigned)i, (unsigned)n); return 0; }
        if (key_of(q) != want[i]) {
            codele_fail(line, "position %u holds item %d, want item %d", (unsigned)i, key_of(q), want[i]);
            return 0;
        }
        p = q;
    }
    p = head;
    for (i = n; i > 0; i--) {
        p = p->prev;
        if (key_of(p) != want[i - 1]) { codele_fail(line, "backward walk: position %u wrong", (unsigned)(i - 1)); return 0; }
    }
    if (p->prev != head) { codele_fail(line, "backward walk does not return to head"); return 0; }
    return 1;
}
#define EXPECT(head, ...) do { static const int w_[] = {__VA_ARGS__}; \
    if (!expect(head, w_, sizeof w_ / sizeof w_[0], __LINE__)) return; } while (0)
#define EXPECT_EMPTY(head) do { if (!expect(head, NULL, 0, __LINE__)) return; } while (0)

static int self_linked(const struct list_node *n) { return n->prev == n && n->next == n; }

static void t_insert(void)
{
    struct list_node h;
    list_init(&h);
    CHECK(list_empty(&h));
    list_insert_after(&h, &mk(0, 0)->link);
    list_insert_after(h.prev, &mk(1, 0)->link);
    list_insert_after(&items[0].link, &mk(2, 0)->link);
    EXPECT(&h, 0, 2, 1);
    CHECK(!list_empty(&h));
    list_insert_after(&h, &mk(3, 0)->link);
    EXPECT(&h, 3, 0, 2, 1);
}

static void t_remove(void)
{
    struct list_node h;
    list_init(&h);
    list_insert_after(&h, &mk(0, 0)->link);
    list_insert_after(h.prev, &mk(1, 0)->link);
    list_insert_after(h.prev, &mk(2, 0)->link);
    list_remove(&items[1].link);
    EXPECT(&h, 0, 2);
    CHECK_MSG(self_linked(&items[1].link), "removed node must be self-linked");
}

static void t_sum(void)
{
    struct list_node h;
    (void)codele_quote;
    list_init(&h);
    CHECK_INT(item_sum(&h), 0);
    list_insert_after(&h, &mk(0, 5)->link);
    list_insert_after(h.prev, &mk(1, -12)->link);
    list_insert_after(h.prev, &mk(2, 1000)->link);
    CHECK_INT(item_sum(&h), 993);
}

static void t_splice(void)
{
    struct list_node a, b;
    list_init(&a); list_init(&b);
    list_insert_after(a.prev, &mk(0, 0)->link);
    list_insert_after(a.prev, &mk(1, 0)->link);
    list_insert_after(b.prev, &mk(2, 0)->link);
    list_insert_after(b.prev, &mk(3, 0)->link);
    list_splice(&a, &b);
    EXPECT(&a, 0, 1, 2, 3);
    EXPECT_EMPTY(&b);
}

static void t_remove_twice(void)
{
    struct list_node h;
    list_init(&h);
    list_insert_after(&h, &mk(0, 0)->link);
    list_insert_after(h.prev, &mk(1, 0)->link);
    list_remove(&items[0].link);
    list_remove(&items[0].link);
    CHECK(self_linked(&items[0].link));
    EXPECT(&h, 1);
}

static void t_remove_ends(void)
{
    struct list_node h;
    int i;
    list_init(&h);
    for (i = 0; i < 4; i++) list_insert_after(h.prev, &mk(i, 0)->link);
    list_remove(&items[0].link);
    EXPECT(&h, 1, 2, 3);
    list_remove(&items[3].link);
    EXPECT(&h, 1, 2);
    list_remove(&items[1].link);
    list_remove(&items[2].link);
    EXPECT_EMPTY(&h);
    CHECK(list_empty(&h));
}

static void t_splice_empty(void)
{
    struct list_node a, b;
    list_init(&a); list_init(&b);
    list_insert_after(a.prev, &mk(0, 0)->link);
    list_splice(&a, &b);
    EXPECT(&a, 0);
    EXPECT_EMPTY(&b);
    list_splice(&b, &a);      /* into an empty destination */
    EXPECT(&b, 0);
    EXPECT_EMPTY(&a);
    list_splice(&a, &b);
    list_insert_after(a.prev, &mk(1, 0)->link);
    EXPECT(&a, 0, 1);
}

static void t_splice_single(void)
{
    struct list_node a, b;
    list_init(&a); list_init(&b);
    list_insert_after(b.prev, &mk(5, 0)->link);
    list_insert_after(a.prev, &mk(1, 0)->link);
    list_insert_after(a.prev, &mk(2, 0)->link);
    list_splice(&a, &b);
    EXPECT(&a, 1, 2, 5);
    list_insert_after(b.prev, &mk(6, 0)->link);
    EXPECT(&b, 6);
}

struct visit { int keys[MAXI]; int n; };

static void record(struct list_node *n, void *ctx)
{
    struct visit *v = ctx;
    if (v->n >= MAXI) {
        codele_fail(__LINE__, "callback called more than %d times (loop never ends?)", MAXI);
        fflush(stdout);
        exit(0);
    }
    v->keys[v->n++] = key_of(n);
}

static void t_for_each(void)
{
    struct list_node h;
    struct visit v;
    int i;
    v.n = 0;
    list_init(&h);
    list_for_each(&h, record, &v);
    CHECK_MSG(v.n == 0, "callback called on an empty list");
    for (i = 0; i < 5; i++) list_insert_after(h.prev, &mk(i, 0)->link);
    list_for_each(&h, record, &v);
    CHECK_INT(v.n, 5);
    for (i = 0; i < 5; i++) CHECK_INT(v.keys[i], i);
}

static void remove_even(struct list_node *n, void *ctx)
{
    record(n, ctx);
    if (key_of(n) % 2 == 0) list_remove(n);
}

static void t_remove_in_callback(void)
{
    struct list_node h;
    struct visit v;
    int i;
    v.n = 0;
    list_init(&h);
    for (i = 0; i < 6; i++) list_insert_after(h.prev, &mk(i, 0)->link);
    list_for_each(&h, remove_even, &v);
    CHECK_MSG(v.n == 6, "visited %d nodes, want 6", v.n);
    for (i = 0; i < 6; i++) CHECK_INT(v.keys[i], i);
    EXPECT(&h, 1, 3, 5);
}

static struct list_node other;
static void move_to_other(struct list_node *n, void *ctx)
{
    record(n, ctx);
    list_remove(n);
    list_insert_after(&other, n);  /* front of another list */
}

static void t_move_in_callback(void)
{
    struct list_node h;
    struct visit v;
    int i;
    v.n = 0;
    list_init(&h);
    list_init(&other);
    list_insert_after(&other, &mk(9, 0)->link);
    for (i = 0; i < 4; i++) list_insert_after(h.prev, &mk(i, 0)->link);
    list_for_each(&h, move_to_other, &v);
    CHECK_MSG(v.n == 4, "visited %d nodes, want 4", v.n);
    for (i = 0; i < 4; i++) CHECK_INT(v.keys[i], i);
    EXPECT_EMPTY(&h);
    EXPECT(&other, 3, 2, 1, 0, 9);
}

static void t_sum_offset(void)
{
    struct list_node h;
    int i;
    int64_t want = 0;
    list_init(&h);
    for (i = 0; i < 40; i++) {
        int val = (i * 7919) % 2001 - 1000;
        mk(i, val)->key = 1000000 + i;   /* key differs from value */
        list_insert_after(&h, &items[i].link);
        want += val;
    }
    CHECK_INT(item_sum(&h), want);
    for (i = 0; i < 40; i++) items[i].key = i;
}

static void t_big_values(void)
{
    struct list_node h;
    int i;
    list_init(&h);
    for (i = 0; i < 4; i++) list_insert_after(&h, &mk(i, INT32_MAX)->link);
    CHECK_INT(item_sum(&h), (int64_t)INT32_MAX * 4);
}

static void t_random(void)
{
    static int model[2][MAXI];
    int mn[2] = {0, 0};
    int where[MAXI];   /* -1 = not in a list, else list index */
    struct list_node heads[2];
    uint32_t s = 7;
    int step, i;
    list_init(&heads[0]); list_init(&heads[1]);
    for (i = 0; i < MAXI; i++) { mk(i, i); where[i] = -1; }
    for (step = 0; step < 3000; step++) {
        int k, l, op, j;
        s = s * 1103515245u + 12345u;
        k = (int)((s >> 16) % MAXI);
        op = (int)((s >> 8) % 4);
        if (where[k] < 0 && op < 3) {
            l = (int)((s >> 4) & 1);
            if (mn[l] == 0 || op == 0) {
                list_insert_after(&heads[l], &items[k].link);
                memmove(model[l] + 1, model[l], (size_t)mn[l] * sizeof(int));
                model[l][0] = k;
            } else {
                int pos = (int)((s >> 2) % (uint32_t)mn[l]);
                list_insert_after(&items[model[l][pos]].link, &items[k].link);
                memmove(model[l] + pos + 2, model[l] + pos + 1, (size_t)(mn[l] - pos - 1) * sizeof(int));
                model[l][pos + 1] = k;
            }
            mn[l]++;
            where[k] = l;
        } else if (where[k] >= 0 && op < 3) {
            l = where[k];
            list_remove(&items[k].link);
            for (j = 0; model[l][j] != k; j++) {}
            memmove(model[l] + j, model[l] + j + 1, (size_t)(mn[l] - j - 1) * sizeof(int));
            mn[l]--;
            where[k] = -1;
        } else {
            l = (int)((s >> 4) & 1);
            list_splice(&heads[l], &heads[!l]);
            for (j = 0; j < mn[!l]; j++) { model[l][mn[l] + j] = model[!l][j]; where[model[!l][j]] = l; }
            mn[l] += mn[!l];
            mn[!l] = 0;
        }
        for (l = 0; l < 2; l++)
            if (!expect(&heads[l], model[l], (size_t)mn[l], __LINE__)) return;
    }
}

TESTS {
    VISIBLE("insert at front, middle and end", t_insert),
    VISIBLE("remove from the middle", t_remove),
    VISIBLE("item_sum over a list", t_sum),
    VISIBLE("splice two lists", t_splice),
    HIDDEN("removing a self-linked node is harmless", t_remove_twice),
    HIDDEN("remove first, last and every element", t_remove_ends),
    HIDDEN("splice with an empty source or destination", t_splice_empty),
    HIDDEN("splice a single-element list", t_splice_single),
    HIDDEN("for_each visits in order, skips empty lists", t_for_each),
    HIDDEN("callback removes the current node", t_remove_in_callback),
    HIDDEN("callback moves nodes to another list", t_move_in_callback),
    HIDDEN("item_sum needs container_of, not a cast", t_sum_offset),
    HIDDEN("item_sum does not overflow int", t_big_values),
    HIDDEN("random inserts, removes and splices", t_random),
} END_TESTS
