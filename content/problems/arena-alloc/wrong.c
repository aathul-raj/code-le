/* Bug: aligns the offset from base instead of the address. That is only
   correct when base itself is aligned, so an odd buffer gives misaligned
   blocks. */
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
    size_t off;

    if (align == 0 || (align & (align - 1)) != 0 || size == 0)
        return NULL;
    off = (a->used + align - 1) & ~(align - 1);
    if (off > a->cap || size > a->cap - off)
        return NULL;
    a->used = off + size;
    return a->base + off;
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
