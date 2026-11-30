#include <limits.h>
#include "test.h"
#include "problem.h"

static struct lru C, D;

static void fresh(struct lru *c, int32_t cap)
{
    memset(c, 0xa5, sizeof *c); /* lru_init must not rely on zeroed memory */
    lru_init(c, cap);
}

/* Compares lru_order() with an expected MRU-first list. */
static char why[200];
static int order_is(const struct lru *c, const int32_t *want, int32_t n)
{
    int32_t got[LRU_CAP_MAX + 8], k, i;
    k = lru_order(c, got);
    if (k != n) { snprintf(why, sizeof why, "lru_order returned %d keys, want %d", (int)k, (int)n); return 0; }
    for (i = 0; i < n; i++)
        if (got[i] != want[i]) {
            snprintf(why, sizeof why, "lru_order: position %d is key %d, want %d", (int)i, (int)got[i], (int)want[i]);
            return 0;
        }
    return 1;
}

#define ORDER(c, ...)                                                         \
    do {                                                                      \
        static const int32_t w_[] = {__VA_ARGS__};                            \
        CHECK_MSG(order_is(c, w_, (int32_t)(sizeof w_ / sizeof w_[0])), "%s", why); \
    } while (0)
#define ORDER_EMPTY(c) CHECK_MSG(order_is(c, NULL, 0), "%s", why)

#define HIT(c, k, want)                                                       \
    do {                                                                      \
        int32_t v_ = 12345;                                                   \
        CHECK_MSG(lru_get(c, k, &v_), "lru_get(%d) missed, want %d", (int)(k), (int)(want)); \
        CHECK_MSG(v_ == (want), "lru_get(%d) gave %d, want %d", (int)(k), (int)v_, (int)(want)); \
    } while (0)
#define MISS(c, k)                                                            \
    do {                                                                      \
        int32_t v_ = 12345;                                                   \
        CHECK_MSG(!lru_get(c, k, &v_), "lru_get(%d) hit, but the key should be absent", (int)(k)); \
        CHECK_MSG(v_ == 12345, "lru_get(%d) missed but changed *value", (int)(k)); \
    } while (0)

static void t_example(void)
{
    (void)codele_quote;
    fresh(&C, 2);
    ORDER_EMPTY(&C);
    lru_put(&C, 1, 10); ORDER(&C, 1);
    lru_put(&C, 2, 20); ORDER(&C, 2, 1);
    HIT(&C, 1, 10);     ORDER(&C, 1, 2);
    lru_put(&C, 3, 30); ORDER(&C, 3, 1);
    MISS(&C, 2);
    lru_put(&C, 1, 11); ORDER(&C, 1, 3);
    lru_put(&C, 4, 40); ORDER(&C, 4, 1);
    HIT(&C, 1, 11); HIT(&C, 4, 40); MISS(&C, 3);
}

static void t_get_refreshes(void)
{
    fresh(&C, 3);
    lru_put(&C, 1, 1); lru_put(&C, 2, 2); lru_put(&C, 3, 3);
    HIT(&C, 1, 1);
    lru_put(&C, 4, 4); /* evicts 2, not 1 */
    ORDER(&C, 4, 1, 3);
    MISS(&C, 2);
}

static void t_update_refreshes(void)
{
    fresh(&C, 3);
    lru_put(&C, 1, 1); lru_put(&C, 2, 2); lru_put(&C, 3, 3);
    lru_put(&C, 1, 100); /* update counts as a use */
    ORDER(&C, 1, 3, 2);
    lru_put(&C, 4, 4);   /* evicts 2 */
    ORDER(&C, 4, 1, 3);
    HIT(&C, 1, 100);
}

static void t_update_no_evict(void)
{
    fresh(&C, 2);
    lru_put(&C, 5, 1); lru_put(&C, 6, 2);
    lru_put(&C, 6, 3); lru_put(&C, 5, 4); lru_put(&C, 6, 5);
    ORDER(&C, 6, 5);
    HIT(&C, 5, 4); HIT(&C, 6, 5);
}

static void t_cap_one(void)
{
    fresh(&C, 1);
    MISS(&C, 0);
    lru_put(&C, 7, 70); HIT(&C, 7, 70);
    lru_put(&C, 8, 80); MISS(&C, 7); HIT(&C, 8, 80);
    lru_put(&C, 8, 81); HIT(&C, 8, 81); ORDER(&C, 8);
    lru_put(&C, 7, 71); ORDER(&C, 7); MISS(&C, 8);
}

static void t_miss_no_change(void)
{
    fresh(&C, 3);
    lru_put(&C, 1, 1); lru_put(&C, 2, 2); lru_put(&C, 3, 3);
    MISS(&C, 9); MISS(&C, -1);
    ORDER(&C, 3, 2, 1);
}

static void t_negative_keys(void)
{
    fresh(&C, 4);
    lru_put(&C, -1, 1); lru_put(&C, INT32_MIN, 2); lru_put(&C, -512, 3); lru_put(&C, INT32_MAX, 4);
    HIT(&C, -1, 1); HIT(&C, INT32_MIN, 2); HIT(&C, -512, 3); HIT(&C, INT32_MAX, 4);
    MISS(&C, 1); MISS(&C, 512); MISS(&C, 0);
    lru_put(&C, 0, 5); /* evicts -1 */
    MISS(&C, -1);
    ORDER(&C, 0, INT32_MAX, -512, INT32_MIN);
}

static void t_values(void)
{
    fresh(&C, 2);
    lru_put(&C, 3, INT32_MIN); lru_put(&C, 4, -1);
    HIT(&C, 3, INT32_MIN); HIT(&C, 4, -1);
}

static void t_collisions(void)
{
    /* Keys that are equal mod 512, mod 65536 and in their low 16 bits:
       a hash that ignores high bits puts them all in one chain. */
    int32_t k;
    fresh(&C, LRU_CAP_MAX);
    for (k = 0; k < LRU_CAP_MAX; k++) lru_put(&C, k * 65536, k);
    for (k = 0; k < LRU_CAP_MAX; k++) HIT(&C, k * 65536, k);
    /* Now evict them in order 0, 1, 2, ... by inserting new colliding keys;
       half way through, keys 0..127 must be gone. */
    for (k = 0; k < LRU_CAP_MAX; k++) {
        lru_put(&C, -(k + 1) * 65536, -k);
        if (k == LRU_CAP_MAX / 2 - 1) {
            int32_t j;
            for (j = 0; j < LRU_CAP_MAX / 2; j++) MISS(&C, j * 65536);
        }
    }
    for (k = 0; k < LRU_CAP_MAX; k++) MISS(&C, k * 65536);
    for (k = 0; k < LRU_CAP_MAX; k++) HIT(&C, -(k + 1) * 65536, -k);
}

static void t_two_caches(void)
{
    fresh(&C, 2);
    fresh(&D, 3);
    lru_put(&C, 1, 1); lru_put(&D, 1, 100);
    lru_put(&C, 2, 2); lru_put(&D, 2, 200);
    lru_put(&C, 3, 3); lru_put(&D, 3, 300);
    MISS(&C, 1); HIT(&D, 1, 100);
    ORDER(&C, 3, 2); ORDER(&D, 1, 3, 2);
}

/* Random operations against a brute-force model: an MRU-first array. */
static int32_t mk[LRU_CAP_MAX], mv[LRU_CAP_MAX];
static int32_t mn;

static int32_t model_find(int32_t key)
{
    int32_t i;
    for (i = 0; i < mn; i++) if (mk[i] == key) return i;
    return -1;
}
static void model_front(int32_t i)
{
    int32_t k = mk[i], v = mv[i];
    for (; i > 0; i--) { mk[i] = mk[i - 1]; mv[i] = mv[i - 1]; }
    mk[0] = k; mv[0] = v;
}

static uint32_t rng = 1234567;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static void random_run(int32_t cap, int32_t keyspace, int ops)
{
    int t;
    fresh(&C, cap);
    mn = 0;
    for (t = 0; t < ops; t++) {
        int32_t key = (int32_t)(rnd() % (uint32_t)keyspace) - keyspace / 2;
        if (rnd() % 8 == 0) key = key * 1048576 + 7; /* far-apart keys too */
        if (rnd() % 2) {
            int32_t v = 12345, i = model_find(key);
            bool hit = lru_get(&C, key, &v);
            CHECK_MSG(hit == (i >= 0), "op %d: lru_get(%d) %s, want %s", t, (int)key,
                      hit ? "hit" : "missed", i >= 0 ? "hit" : "miss");
            if (i >= 0) {
                CHECK_MSG(v == mv[i], "op %d: lru_get(%d) = %d, want %d", t, (int)key, (int)v, (int)mv[i]);
                model_front(i);
            }
        } else {
            int32_t v = (int32_t)rnd(), i = model_find(key);
            lru_put(&C, key, v);
            if (i < 0) {
                if (mn < cap) mn++;
                i = mn - 1; /* new slot, or the LRU one being evicted */
                mk[i] = key;
            }
            mv[i] = v;
            model_front(i);
        }
        if (t % 97 == 0) CHECK_MSG(order_is(&C, mk, mn), "op %d: %s", t, why);
    }
    CHECK_MSG(order_is(&C, mk, mn), "end: %s", why);
}

static void t_random_small(void) { random_run(5, 12, 20000); }
static void t_random_full(void)  { random_run(LRU_CAP_MAX, 600, 60000); }

TESTS {
    VISIBLE("statement example", t_example),
    VISIBLE("get makes an entry most recent", t_get_refreshes),
    VISIBLE("put on an existing key makes it most recent", t_update_refreshes),
    HIDDEN("updates never evict", t_update_no_evict),
    HIDDEN("capacity 1", t_cap_one),
    HIDDEN("a miss changes nothing", t_miss_no_change),
    HIDDEN("negative keys, INT32_MIN and INT32_MAX", t_negative_keys),
    HIDDEN("extreme values", t_values),
    HIDDEN("256 keys that collide in naive hashes", t_collisions),
    HIDDEN("two caches at once", t_two_caches),
    HIDDEN("20000 random ops, capacity 5", t_random_small),
    HIDDEN("60000 random ops, capacity 256", t_random_full),
} END_TESTS
