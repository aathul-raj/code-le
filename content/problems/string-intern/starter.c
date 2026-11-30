#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "problem.h"

uint32_t fnv1a(const char *s)
{
    (void)s;
    return 0;
}

int intern_init(InternTable *t, char *pool, size_t pool_cap)
{
    t->slots = calloc(8, sizeof *t->slots);
    if (!t->slots)
        return -1;
    t->cap = 8;
    t->count = 0;
    t->pool = pool;
    t->pool_cap = pool_cap;
    t->pool_used = 0;
    return 0;
}

const char *intern(InternTable *t, const char *s)
{
    /* your code here */
    (void)t; (void)s;
    return NULL;
}

const char *intern_lookup(const InternTable *t, const char *s)
{
    (void)t; (void)s;
    return NULL;
}

void intern_free(InternTable *t)
{
    free(t->slots);
    t->slots = NULL;
    t->cap = t->count = 0;
}
