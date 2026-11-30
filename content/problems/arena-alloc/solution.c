#include <stddef.h>
#include <stdint.h>
#include "problem.h"

void arena_init(Arena *a, void *buf, size_t cap)
{
    a->base = buf;
    a->cap = cap;
    a->used = 0;
}

void *arena_alloc(Arena *a, size_t size, size_t align)
{
    uintptr_t cur;
    size_t pad, left;

    /* A power of two has exactly one bit set, so clearing the lowest set
       bit (x & (x - 1)) leaves zero. 0 must be rejected separately. */
    if (align == 0 || (align & (align - 1)) != 0 || size == 0)
        return NULL;

    /* Pad so the *address* is aligned. (-cur) & (align - 1) is the distance
       up to the next multiple of align, computed without cur + align - 1,
       which could wrap for a large align. */
    cur = (uintptr_t)(a->base + a->used);
    pad = (size_t)((0 - cur) & (uintptr_t)(align - 1));

    /* Compare against what is left instead of adding: used + pad + size
       could overflow and look small. */
    left = a->cap - a->used;
    if (pad > left || size > left - pad)
        return NULL;

    a->used += pad;
    {
        void *p = a->base + a->used;
        a->used += size;
        return p;
    }
}

void arena_reset(Arena *a)
{
    a->used = 0;
}

ArenaMark arena_mark(const Arena *a)
{
    return a->used;
}

void arena_release(Arena *a, ArenaMark m)
{
    if (m <= a->used)
        a->used = m;
}
