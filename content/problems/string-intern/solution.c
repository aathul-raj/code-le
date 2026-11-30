#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "problem.h"

/* FNV-1a: xor in each byte, then multiply by the FNV prime. uint32_t
   arithmetic wraps mod 2^32, which is exactly what the algorithm wants. */
uint32_t fnv1a(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    uint32_t h = 2166136261u;
    while (*p) {
        h ^= *p++;
        h *= 16777619u;
    }
    return h;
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

/* Returns the slot holding s, or the empty slot where it would go. The load
   factor stays <= 70%, so there is always an empty slot to stop at. */
static size_t probe(const char **slots, size_t cap, const char *s)
{
    size_t mask = cap - 1, i = fnv1a(s) & mask;
    while (slots[i] && strcmp(slots[i], s) != 0)
        i = (i + 1) & mask;
    return i;
}

static int grow(InternTable *t)
{
    size_t ncap = t->cap * 2, i;
    const char **ns = calloc(ncap, sizeof *ns);
    if (!ns)
        return -1;
    /* Re-hash: a string's home depends on cap, so slots can't be copied
       across as they are. Stored strings are distinct, so probe() always
       lands on an empty slot here. */
    for (i = 0; i < t->cap; i++)
        if (t->slots[i])
            ns[probe(ns, ncap, t->slots[i])] = t->slots[i];
    free(t->slots);
    t->slots = ns;
    t->cap = ncap;
    return 0;
}

const char *intern(InternTable *t, const char *s)
{
    size_t i = probe(t->slots, t->cap, s), len;
    char *copy;

    if (t->slots[i])
        return t->slots[i];          /* already interned: no pool needed */

    len = strlen(s) + 1;
    if (len > t->pool_cap - t->pool_used)
        return NULL;
    if ((t->count + 1) * 10 > t->cap * 7) {
        if (grow(t) != 0)
            return NULL;
        i = probe(t->slots, t->cap, s);
    }
    copy = t->pool + t->pool_used;
    memcpy(copy, s, len);
    t->pool_used += len;
    t->slots[i] = copy;
    t->count++;
    return copy;
}

const char *intern_lookup(const InternTable *t, const char *s)
{
    return t->slots[probe(t->slots, t->cap, s)];
}

void intern_free(InternTable *t)
{
    free(t->slots);
    t->slots = NULL;
    t->cap = t->count = 0;
}
