/* Bug: block_index only checks that ptr is inside the pool, not that it is
   the start of a block. An interior pointer maps to its block, so freeing
   it "frees" the block (or counts a bogus double free), and pool_owns says
   true for it. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "problem.h"

#define P sizeof(void *)

/* The free-list link lives in the block's first P bytes. memcpy keeps this
   free of aliasing and alignment worries. */
static void *next_of(const void *block)
{
    void *n;
    memcpy(&n, block, sizeof n);
    return n;
}

static void set_next(void *block, void *next)
{
    memcpy(block, &next, sizeof next);
}

size_t pool_init(Pool *p, void *buf, size_t buf_size, size_t block_size)
{
    unsigned char *b = buf;
    uintptr_t addr = (uintptr_t)b;
    size_t pad = (size_t)((0 - addr) & (uintptr_t)(P - 1)), i, n;

    memset(p, 0, sizeof *p);
    if (block_size == 0)
        block_size = 1;
    if (block_size > SIZE_MAX - (P - 1))
        return 0;                                  /* rounding would wrap */
    p->stride = (block_size + P - 1) / P * P;
    if (pad >= buf_size)
        return 0;
    p->base = b + pad;
    n = (buf_size - pad) / p->stride;
    if (n > POOL_MAX_BLOCKS)
        n = POOL_MAX_BLOCKS;
    p->nblocks = n;

    /* Thread the list in address order: block i points to block i + 1. */
    for (i = 0; i < n; i++)
        set_next(p->base + i * p->stride, i + 1 < n ? p->base + (i + 1) * p->stride : NULL);
    p->free_list = n ? p->base : NULL;
    return n;
}

static long long block_index(const Pool *p, const void *ptr)
{
    uintptr_t a = (uintptr_t)ptr, b = (uintptr_t)p->base;

    if (p->nblocks == 0 || a < b || a >= b + p->nblocks * p->stride)
        return -1;
    return (long long)((a - b) / p->stride);
}

bool pool_owns(const Pool *p, const void *ptr)
{
    return block_index(p, ptr) >= 0;
}

void *pool_alloc(Pool *p)
{
    void *blk = p->free_list;

    if (!blk)
        return NULL;
    p->free_list = next_of(blk);
    p->live[block_index(p, blk)] = 1;
    p->in_use++;
    return blk;
}

void pool_free(Pool *p, void *ptr)
{
    long long i;

    if (!ptr)
        return;
    i = block_index(p, ptr);
    if (i < 0 || !p->live[i]) {
        p->invalid_frees++;                        /* foreign or double free */
        return;
    }
    p->live[i] = 0;
    set_next(ptr, p->free_list);
    p->free_list = ptr;
    p->in_use--;
}
