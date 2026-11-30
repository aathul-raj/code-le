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
    /* your code here */
    (void)a; (void)size; (void)align;
    return NULL;
}

void arena_reset(Arena *a)
{
    (void)a;
}

ArenaMark arena_mark(const Arena *a)
{
    (void)a;
    return 0;
}

void arena_release(Arena *a, ArenaMark m)
{
    (void)a; (void)m;
}
