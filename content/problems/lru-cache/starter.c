#include "problem.h"

void lru_init(struct lru *c, int32_t capacity)
{
    /* your code here */
    c->capacity = capacity;
    c->count = 0;
}

bool lru_get(struct lru *c, int32_t key, int32_t *value)
{
    /* your code here */
    (void)c; (void)key; (void)value;
    return false;
}

void lru_put(struct lru *c, int32_t key, int32_t value)
{
    /* your code here */
    (void)c; (void)key; (void)value;
}

int32_t lru_order(const struct lru *c, int32_t *keys)
{
    /* your code here */
    (void)c; (void)keys;
    return 0;
}
