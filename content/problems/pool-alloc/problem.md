---
title: pool_alloc
summary: a fixed-size block allocator with an intrusive free list and double-free detection
kind: fn
topics: [memory, pointers, structs]
difficulty: 3
minutes: 25
refs: [alignment, pointers, stdint.h]
---

## SYNOPSIS

```c
#include "problem.h"

#define POOL_MAX_BLOCKS 256

typedef struct {
    unsigned char *base;      /* first block */
    size_t stride;            /* bytes from one block to the next */
    size_t nblocks;
    void *free_list;          /* first free block, or NULL */
    size_t in_use;            /* blocks currently allocated */
    size_t invalid_frees;     /* debug counter, see pool_free */
    unsigned char live[POOL_MAX_BLOCKS];  /* live[i] = 1 if block i is allocated */
} Pool;

size_t pool_init(Pool *p, void *buf, size_t buf_size, size_t block_size);
void  *pool_alloc(Pool *p);
void   pool_free(Pool *p, void *ptr);
bool   pool_owns(const Pool *p, const void *ptr);
```

## DESCRIPTION

A pool carves a caller buffer into equal blocks and hands them out in O(1).
Free blocks are kept on a singly linked **free list threaded through the
blocks themselves**: the first `sizeof(void *)` bytes of every free block
hold the address of the next free block (NULL for the last one). Read and
write that pointer with `memcpy`, or through a `void **`, since the block is
aligned for it.

Let `P = sizeof(void *)` (4 on the wasm target, 8 on 64-bit hosts).

**pool_init()** lays out the pool over the *buf_size* bytes at *buf*:

- `stride` is *block_size* rounded **up** to a multiple of `P` (a
  *block_size* of 0 counts as 1, so the smallest stride is `P`).
- `base` is the first address at or after *buf* that is a multiple of `P`.
  *buf* may have any alignment.
- `nblocks` is how many whole strides fit between `base` and
  `buf + buf_size`, capped at `POOL_MAX_BLOCKS`. If `base` is beyond the end,
  or the rounding of *block_size* overflows `size_t`, `nblocks` is 0.
- Block *i* starts at `base + i * stride`. Initially every block is free and
  the list runs in address order: `free_list` is block 0, block 0 points to
  block 1, and so on. Set `in_use = invalid_frees = 0` and clear `live`.

It returns `nblocks`. When `nblocks` is 0, `base` and `stride` are
unspecified and every **pool_alloc()** fails.

**pool_alloc()** pops the first block off the free list and returns it, or
returns NULL when none is free.

**pool_free()** returns a block to the **front** of the free list, so the
next **pool_alloc()** hands it out again (LIFO). `pool_free(p, NULL)` does
nothing. If *ptr* is not the start of a block of this pool, or the block is
already free (a **double free**), **pool_free()** changes nothing except
incrementing `invalid_frees`. Both cases must be detected in O(1); that is
what `live` is for.

**pool_owns()** returns true exactly when *ptr* is the start of one of the
`nblocks` blocks, allocated or not. Interior pointers, the one-past-the-end
address, the padding before `base`, and the leftover bytes after the last
block are not owned. *ptr* may point into an unrelated object.

## RETURN VALUE

**pool_init()** returns the number of blocks. **pool_alloc()** returns a
block or NULL. **pool_owns()** returns true or false.

## EXAMPLES

```
On wasm (P = 4), buf at address 0x1001, buf_size 64, block_size 10:
stride = 12, base = 0x1004, nblocks = (0x1041 - 0x1004) / 12 = 5
pool_alloc  -> 0x1004   pool_alloc -> 0x1010
pool_free(0x1004); pool_alloc -> 0x1004 again
pool_owns(0x1010) -> true     pool_owns(0x1011) -> false
pool_free(0x1011)             invalid_frees = 1, nothing else changes
pool_free(0x1010); pool_free(0x1010)   second call: invalid_frees = 2
```

## CONSTRAINTS

- No allocation, no loops over the blocks except in **pool_init()**: alloc,
  free and owns are O(1).
- Touch only `[base, base + nblocks * stride)` of the buffer.
- Compare and subtract addresses as `uintptr_t`, never with `<` on pointers
  that might belong to different objects.
