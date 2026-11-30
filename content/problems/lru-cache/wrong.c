/* Bug: lru_put on an existing key replaces the value but does not move the
   entry to the front of the recency list, so a freshly updated key can be
   evicted next. */
#include "problem.h"

/* Fibonacci hashing: multiply by 2^32 / phi and keep the top 9 bits. Doing it
   on uint32_t means negative keys are fine (no negative %), and keys that
   differ only in high bits still spread out. */
static int32_t bucket_of(int32_t key)
{
    return (int32_t)(((uint32_t)key * 2654435769u) >> (32 - 9)); /* 512 = 2^9 */
}

static int32_t find(const struct lru *c, int32_t key)
{
    int32_t i;
    for (i = c->bucket[bucket_of(key)]; i != LRU_NIL; i = c->e[i].chain)
        if (c->e[i].key == key)
            return i;
    return LRU_NIL;
}

/* Recency list primitives. */
static void unlink_entry(struct lru *c, int32_t i)
{
    struct lru_entry *x = &c->e[i];
    if (x->prev != LRU_NIL) c->e[x->prev].next = x->next; else c->head = x->next;
    if (x->next != LRU_NIL) c->e[x->next].prev = x->prev; else c->tail = x->prev;
}

static void push_front(struct lru *c, int32_t i)
{
    c->e[i].prev = LRU_NIL;
    c->e[i].next = c->head;
    if (c->head != LRU_NIL) c->e[c->head].prev = i; else c->tail = i;
    c->head = i;
}

static void touch(struct lru *c, int32_t i)
{
    if (c->head != i) {
        unlink_entry(c, i);
        push_front(c, i);
    }
}

/* Remove entry i from its hash chain. */
static void unchain(struct lru *c, int32_t i)
{
    int32_t *link = &c->bucket[bucket_of(c->e[i].key)];
    while (*link != i)
        link = &c->e[*link].chain;
    *link = c->e[i].chain;
}

void lru_init(struct lru *c, int32_t capacity)
{
    int32_t b;
    c->capacity = capacity;
    c->count = 0;
    c->head = c->tail = LRU_NIL;
    for (b = 0; b < LRU_NBUCKETS; b++)
        c->bucket[b] = LRU_NIL;
}

bool lru_get(struct lru *c, int32_t key, int32_t *value)
{
    int32_t i = find(c, key);
    if (i == LRU_NIL)
        return false;
    *value = c->e[i].value;
    touch(c, i);
    return true;
}

void lru_put(struct lru *c, int32_t key, int32_t value)
{
    int32_t i = find(c, key), b;

    if (i != LRU_NIL) {
        c->e[i].value = value; /* BUG: forgets that an update is also a use */
        return;
    }
    if (c->count < c->capacity) {
        i = c->count++;
    } else {
        i = c->tail; /* evict and recycle the least recently used slot */
        unlink_entry(c, i);
        unchain(c, i);
    }
    c->e[i].key = key;
    c->e[i].value = value;
    b = bucket_of(key);
    c->e[i].chain = c->bucket[b];
    c->bucket[b] = i;
    push_front(c, i);
}

int32_t lru_order(const struct lru *c, int32_t *keys)
{
    int32_t n = 0, i;
    for (i = c->head; i != LRU_NIL; i = c->e[i].next)
        keys[n++] = c->e[i].key;
    return n;
}
