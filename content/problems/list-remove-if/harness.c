#include "test.h"
#include "problem.h"

#define MAXN 2000
static struct node pool[MAXN];

/* Builds a list from vals and returns its head. */
static struct node *build(const int *vals, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        pool[i].value = vals[i];
        pool[i].next = i + 1 < n ? &pool[i + 1] : NULL;
    }
    return n ? &pool[0] : NULL;
}

static int check(const struct node *h, const int *want, size_t n, int line)
{
    size_t i;
    for (i = 0; i < n; i++, h = h->next) {
        if (!h) { codele_fail(line, "list ends after %u nodes, want %u", (unsigned)i, (unsigned)n); return 0; }
        if (h->value != want[i]) {
            codele_fail(line, "node %u has value %d, want %d", (unsigned)i, h->value, want[i]);
            return 0;
        }
    }
    if (h) { codele_fail(line, "list is longer than %u nodes", (unsigned)n); return 0; }
    return 1;
}
#define EXPECT(h, ...) do { static const int w_[] = {__VA_ARGS__}; \
    if (!check(h, w_, sizeof w_ / sizeof w_[0], __LINE__)) return; } while (0)
#define BUILD(...) do { static const int v_[] = {__VA_ARGS__}; \
    head = build(v_, sizeof v_ / sizeof v_[0]); } while (0)

/* Predicate state: records the order of calls. */
static int calls;
static const struct node *seen[MAXN];

static bool is_even(const struct node *n, void *ctx)
{
    (void)ctx;
    if (calls < MAXN) seen[calls] = n;
    calls++;
    return n->value % 2 == 0;
}

static bool equals(const struct node *n, void *ctx)
{
    calls++;
    return n->value == *(const int *)ctx;
}

static void t_example(void)
{
    struct node *head;
    (void)codele_quote;
    BUILD(1, 2, 3, 4, 4, 5);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 3);
    EXPECT(head, 1, 3, 5);
    list_reverse(&head);
    EXPECT(head, 5, 3, 1);
}

static void t_head(void)
{
    struct node *head;
    BUILD(2, 2, 7);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 2);
    EXPECT(head, 7);
    CHECK(head == &pool[2]);
}

static void t_ctx(void)
{
    struct node *head;
    int target = 9;
    BUILD(9, 1, 9, 2, 9);
    CHECK_UINT(list_remove_if(&head, equals, &target), 3);
    EXPECT(head, 1, 2);
}

static void t_consecutive(void)
{
    struct node *head;
    BUILD(1, 2, 4, 6, 3, 8, 10, 5);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 5);
    EXPECT(head, 1, 3, 5);
}

static void t_all(void)
{
    struct node *head;
    BUILD(2, 4, 6, 8);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 4);
    CHECK_MSG(head == NULL, "removing every node must leave an empty list");
}

static void t_last(void)
{
    struct node *head;
    BUILD(1, 3, 5, 6);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 1);
    EXPECT(head, 1, 3, 5);
    CHECK(pool[2].next == NULL);
}

static void t_none(void)
{
    struct node *head;
    BUILD(1, 3, 5);
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 0);
    EXPECT(head, 1, 3, 5);
    CHECK(head == &pool[0]);
}

static void t_empty(void)
{
    struct node *head = NULL;
    calls = 0;
    CHECK_UINT(list_remove_if(&head, is_even, NULL), 0);
    CHECK(head == NULL);
    CHECK_INT(calls, 0);
    list_reverse(&head);
    CHECK(head == NULL);
}

static void t_calls(void)
{
    struct node *head;
    int i;
    BUILD(2, 1, 4, 4, 3, 6);
    calls = 0;
    list_remove_if(&head, is_even, NULL);
    CHECK_MSG(calls == 6, "pred called %d times for 6 nodes", calls);
    for (i = 0; i < 6; i++)
        CHECK_MSG(seen[i] == &pool[i], "call %d was for the wrong node (want list order)", i);
}

static void t_reverse_small(void)
{
    struct node *head;
    BUILD(42);
    list_reverse(&head);
    EXPECT(head, 42);
    CHECK(head->next == NULL);
    BUILD(1, 2);
    list_reverse(&head);
    EXPECT(head, 2, 1);
}

static void t_alternating(void)
{
    static int vals[MAXN], want[MAXN];
    struct node *head;
    size_t i, nw = 0;
    uint32_t s = 5;
    for (i = 0; i < MAXN; i++) {
        s = s * 1103515245u + 12345u;
        vals[i] = (int)((s >> 16) % 1000);
        if (vals[i] % 2) want[nw++] = vals[i];
    }
    head = build(vals, MAXN);
    calls = 0;
    CHECK_UINT(list_remove_if(&head, is_even, NULL), MAXN - nw);
    CHECK_INT(calls, MAXN);
    if (!check(head, want, nw, __LINE__)) return;
    list_reverse(&head);
    for (i = 0; i < nw / 2; i++) { int t = want[i]; want[i] = want[nw - 1 - i]; want[nw - 1 - i] = t; }
    if (!check(head, want, nw, __LINE__)) return;
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("matching nodes at the head", t_head),
    VISIBLE("predicate with a ctx argument", t_ctx),
    HIDDEN("several matches in a row", t_consecutive),
    HIDDEN("every node matches", t_all),
    HIDDEN("only the last node matches", t_last),
    HIDDEN("no node matches", t_none),
    HIDDEN("empty list", t_empty),
    HIDDEN("pred called once per node, in order", t_calls),
    HIDDEN("reverse one and two nodes", t_reverse_small),
    HIDDEN("2000 random nodes, remove then reverse", t_alternating),
} END_TESTS
