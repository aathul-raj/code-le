#ifndef LRU_CACHE_H
#define LRU_CACHE_H
#include <stdbool.h>
#include <stdint.h>

#define LRU_CAP_MAX 256  /* largest capacity */
#define LRU_NBUCKETS 512 /* hash buckets, a power of two */
#define LRU_NIL (-1)     /* "no entry" in any index field */

struct lru_entry {
    int32_t key;
    int32_t value;
    int32_t prev;  /* recency list: more recently used neighbour, or LRU_NIL */
    int32_t next;  /* recency list: less recently used neighbour, or LRU_NIL */
    int32_t chain; /* next entry in the same hash bucket, or LRU_NIL */
};

struct lru {
    int32_t capacity;              /* 1 .. LRU_CAP_MAX */
    int32_t count;                 /* entries in use: e[0] .. e[count - 1] */
    int32_t head;                  /* most recently used entry, or LRU_NIL */
    int32_t tail;                  /* least recently used entry, or LRU_NIL */
    int32_t bucket[LRU_NBUCKETS];  /* first entry of each hash chain, or LRU_NIL */
    struct lru_entry e[LRU_CAP_MAX];
};

void lru_init(struct lru *c, int32_t capacity);
bool lru_get(struct lru *c, int32_t key, int32_t *value);
void lru_put(struct lru *c, int32_t key, int32_t value);
int32_t lru_order(const struct lru *c, int32_t *keys);

#endif
