#include "test.h"
#include "problem.h"

#define GUARD 4
#define CANARY 0x5a5a5a5a
static int area[TOPO_MAX_N + 2 * GUARD];
static int *const order = area + GUARD;
static struct edge E[TOPO_MAX_M];

static int run(int n, const struct edge *e, int m)
{
    int i;
    for (i = 0; i < TOPO_MAX_N + 2 * GUARD; i++) area[i] = CANARY;
    return topo_sort(n, e, m, n ? order : NULL);
}
static int guards_ok(int n)
{
    int i;
    for (i = 0; i < GUARD; i++)
        if (area[i] != CANARY || order[n + i] != CANARY) return 0;
    return 1;
}

/* Independent check of the result: a permutation, every edge respected, and
   at each position the smallest node whose predecessors are all placed. */
static char why[160];
static int verify(int n, const struct edge *e, int m)
{
    static int pos[TOPO_MAX_N];
    static unsigned char placed[TOPO_MAX_N];
    static int pending[TOPO_MAX_N]; /* unplaced predecessors (edge copies) */
    int i, k;
    for (i = 0; i < n; i++) { pos[i] = -1; placed[i] = 0; pending[i] = 0; }
    for (i = 0; i < n; i++) {
        if (order[i] < 0 || order[i] >= n || pos[order[i]] >= 0) {
            snprintf(why, sizeof why, "order[%d] = %d is out of range or repeated", i, order[i]);
            return 0;
        }
        pos[order[i]] = i;
    }
    for (k = 0; k < m; k++) {
        if (pos[e[k].from] > pos[e[k].to]) {
            snprintf(why, sizeof why, "edge %d->%d violated (%d placed at %d, %d at %d)",
                     e[k].from, e[k].to, e[k].from, pos[e[k].from], e[k].to, pos[e[k].to]);
            return 0;
        }
        pending[e[k].to]++;
    }
    for (i = 0; i < n; i++) {
        int smallest = 0;
        while (placed[smallest] || pending[smallest]) smallest++;
        if (order[i] != smallest) {
            snprintf(why, sizeof why, "order[%d] = %d, but %d was ready and is smaller",
                     i, order[i], smallest);
            return 0;
        }
        placed[smallest] = 1;
        for (k = 0; k < m; k++) if (e[k].from == smallest) pending[e[k].to]--;
    }
    return 1;
}

#define EXPECT_DAG(n, e, m)                                                   \
    do {                                                                      \
        int r_ = run(n, e, m);                                                \
        CHECK_MSG(guards_ok(n), "wrote outside order[0..n-1]");               \
        CHECK_MSG(r_ == (n), "returned %d, want %d (the graph is acyclic)", r_, (int)(n)); \
        CHECK_MSG(verify(n, e, m), "%s", why);                                \
    } while (0)

#define EXPECT_CYCLE(n, e, m)                                                 \
    do {                                                                      \
        int r_ = run(n, e, m);                                                \
        CHECK_MSG(guards_ok(n), "wrote outside order[0..n-1]");               \
        CHECK_MSG(r_ == -1, "returned %d, want -1 (the graph has a cycle)", r_); \
    } while (0)

#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

static void t_example(void)
{
    static const struct edge e[] = {{5, 2}, {5, 0}, {4, 0}, {4, 1}, {2, 3}, {3, 1}};
    static const int want[] = {4, 5, 0, 2, 3, 1};
    (void)codele_quote;
    EXPECT_DAG(6, e, LEN(e));
    CHECK_MEM(order, want, sizeof want);
}
static void t_small(void)
{
    static const struct edge e[] = {{2, 0}};
    static const int want[] = {1, 2, 0};
    EXPECT_DAG(3, e, LEN(e));
    CHECK_MEM(order, want, sizeof want);
}
static void t_triangle(void)
{
    static const struct edge e[] = {{0, 1}, {1, 2}, {2, 0}};
    EXPECT_CYCLE(3, e, LEN(e));
}
static void t_no_edges(void)
{
    static const int want[] = {0, 1, 2, 3};
    EXPECT_DAG(4, NULL, 0);
    CHECK_MEM(order, want, sizeof want);
}
static void t_empty(void) { CHECK_INT(run(0, NULL, 0), 0); CHECK_MSG(guards_ok(0), "wrote into order with n = 0"); }
static void t_self_loop(void)
{
    static const struct edge e[] = {{0, 1}, {2, 2}, {1, 3}};
    EXPECT_CYCLE(4, e, LEN(e));
}
static void t_duplicates(void)
{
    static const struct edge e[] = {{3, 1}, {3, 1}, {0, 2}, {3, 1}, {1, 0}, {0, 2}};
    static const int want[] = {3, 1, 0, 2};
    EXPECT_DAG(4, e, LEN(e));
    CHECK_MEM(order, want, sizeof want);
}
static void t_partial_cycle(void)
{
    /* Most nodes can be placed; the cycle 4 -> 5 -> 6 -> 4 sits at the end. */
    static const struct edge e[] = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 4}, {7, 0}};
    EXPECT_CYCLE(8, e, LEN(e));
}
static void t_cycle_blocks_tail(void)
{
    /* A 2-cycle early on blocks nodes that depend on it. */
    static const struct edge e[] = {{1, 2}, {2, 1}, {2, 3}, {0, 3}};
    EXPECT_CYCLE(4, e, LEN(e));
}
static void t_greedy_not_reverse(void)
{
    /* The smallest ready node wins even if that delays node 0. */
    static const struct edge e[] = {{3, 0}, {2, 3}, {1, 4}};
    static const int want[] = {1, 2, 3, 0, 4};
    EXPECT_DAG(5, e, LEN(e));
    CHECK_MEM(order, want, sizeof want);
}
static void t_chain_reversed(void)
{
    /* n-1 -> n-2 -> ... -> 0: only one valid order. */
    int i, n = TOPO_MAX_N;
    for (i = 0; i < n - 1; i++) { E[i].from = i + 1; E[i].to = i; }
    EXPECT_DAG(n, E, n - 1);
    CHECK_INT(order[0], n - 1);
    CHECK_INT(order[n - 1], 0);
}

static uint32_t rng = 8086;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static int perm[TOPO_MAX_N];

/* Random DAG: edges always go from an earlier to a later node of a random
   hidden permutation, so it is acyclic. */
static int random_dag(int n, int m)
{
    int i, k;
    for (i = 0; i < n; i++) perm[i] = i;
    for (i = n - 1; i > 0; i--) { int j = (int)(rnd() % (uint32_t)(i + 1)), t = perm[i]; perm[i] = perm[j]; perm[j] = t; }
    for (k = 0; k < m; k++) {
        int a = (int)(rnd() % (uint32_t)n), b = (int)(rnd() % (uint32_t)n);
        if (a == b) b = (a + 1) % n;
        if (a > b) { int t = a; a = b; b = t; }
        E[k].from = perm[a]; E[k].to = perm[b];
    }
    return m;
}

static void t_random_small(void)
{
    int t;
    for (t = 0; t < 300; t++) {
        int n = 2 + (int)(rnd() % 12), m = random_dag(n, (int)(rnd() % 20));
        EXPECT_DAG(n, E, m);
    }
}
static void t_random_big(void)
{
    int m = random_dag(TOPO_MAX_N, TOPO_MAX_M);
    EXPECT_DAG(TOPO_MAX_N, E, m);
}
static void t_random_big_cycle(void)
{
    /* Same kind of DAG, plus a path perm[0] -> perm[1] -> perm[2] and a back
       edge perm[2] -> perm[0]. */
    int m = random_dag(TOPO_MAX_N, TOPO_MAX_M - 3);
    E[m].from = perm[0]; E[m].to = perm[1]; m++;
    E[m].from = perm[1]; E[m].to = perm[2]; m++;
    E[m].from = perm[2]; E[m].to = perm[0]; m++;
    EXPECT_CYCLE(TOPO_MAX_N, E, m);
}

TESTS {
    VISIBLE("statement example", t_example),
    VISIBLE("one edge 2->0", t_small),
    VISIBLE("three-node cycle", t_triangle),
    VISIBLE("no edges", t_no_edges),
    HIDDEN("n = 0", t_empty),
    HIDDEN("self-loop", t_self_loop),
    HIDDEN("duplicate edges", t_duplicates),
    HIDDEN("cycle after most nodes are placed", t_partial_cycle),
    HIDDEN("2-cycle blocking a later node", t_cycle_blocks_tail),
    HIDDEN("smallest ready node, not smallest node first", t_greedy_not_reverse),
    HIDDEN("1000-node chain in reverse", t_chain_reversed),
    HIDDEN("300 random small DAGs", t_random_small),
    HIDDEN("1000 nodes, 20000 random edges", t_random_big),
    HIDDEN("large DAG plus one 3-cycle", t_random_big_cycle),
} END_TESTS
