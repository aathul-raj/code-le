---
title: int_vector
summary: a growable array of int that survives allocation failure
kind: fn
introduces: [dynamic-arrays]
reviews: [heap, structs, bytes]
rating: 1700
minutes: 20
refs: [malloc]
reading:
  - { title: "man 3 realloc", url: "https://man7.org/linux/man-pages/man3/realloc.3p.html" }
  - { title: "Wikipedia: dynamic array (geometric expansion and amortised cost)", url: "https://en.wikipedia.org/wiki/Dynamic_array" }
takeaway: "Grow a dynamic array geometrically, check the byte count for overflow before asking for it, and keep realloc's result in a temporary: on failure the old block is still yours and still holds your data."
---

## SYNOPSIS

```c
#include "problem.h"

typedef struct {
    void *(*realloc_fn)(void *ctx, void *ptr, size_t size);
    void  (*free_fn)(void *ctx, void *ptr);
    void  *ctx;
} Allocator;

typedef struct {
    int *data;
    size_t len;
    size_t cap;
    const Allocator *alloc;
} IntVec;

void vec_init(IntVec *v, const Allocator *a);
int  vec_push(IntVec *v, int x);
int  vec_pop(IntVec *v, int *out);
int  vec_insert_at(IntVec *v, size_t i, int x);
int  vec_remove_at(IntVec *v, size_t i, int *out);
void vec_free(IntVec *v);
```

## DESCRIPTION

A dynamic array of `int`. Elements `data[0 .. len-1]` are live; `cap` is the
number of `int`s the block at `data` can hold. All memory comes from the
**Allocator** the vector was initialised with: call
`a->realloc_fn(a->ctx, ptr, size)` and `a->free_fn(a->ctx, ptr)`, never
`malloc`, `realloc` or `free` directly. **realloc_fn** behaves like
`realloc(3)`. With *ptr* NULL it allocates. **On failure it returns NULL and
leaves the old block allocated and unchanged.** It may move the block even
when it succeeds.

**vec_init()** sets `data = NULL`, `len = cap = 0`, `alloc = a`. It does not
allocate.

**vec_push()** appends *x*. **vec_insert_at()** inserts *x* before index *i*,
shifting `data[i ..]` up one. `i == len` appends; `i > len` is an error.

Both grow the array when `len == cap`. The new capacity is **4 if cap is 0,
otherwise 2 * cap**, obtained with one call
`realloc_fn(ctx, data, new_cap * sizeof(int))`. If that size would
overflow `size_t`, fail without calling **realloc_fn**. If **realloc_fn**
returns NULL, fail. **A failed call leaves the vector exactly as it was**:
same `data`, `len`, `cap` and contents, and nothing leaked.

**vec_pop()** removes the last element and stores it in `*out`.
**vec_remove_at()** removes `data[i]`, shifting later elements down, and
stores it in `*out` unless *out* is NULL. Removal never shrinks the
allocation.

**vec_free()** releases the block with **free_fn** (only if `data` is not
NULL) and resets `data`, `len` and `cap` to empty. The vector may be used
again afterwards.

## RETURN VALUE

**vec_push()**, **vec_pop()**, **vec_insert_at()** and **vec_remove_at()**
return 0 on success and -1 on failure (allocation failure or overflow, pop
from an empty vector, index out of range). On failure nothing is modified,
including `*out`.

## EXAMPLES

```
vec_init(&v, &a);                    data NULL, cap 0
vec_push(&v, 10)    -> 0             realloc_fn(ctx, NULL, 16), cap 4
vec_push(&v, 20); vec_push(&v, 30);
vec_insert_at(&v, 0, 5)  -> 0        {5, 10, 20, 30}
vec_push(&v, 40)    -> 0             realloc_fn(ctx, data, 32), cap 8
vec_remove_at(&v, 1, &x) -> 0        x = 10, {5, 20, 30, 40}
vec_insert_at(&v, 9, 1)  -> -1       9 > len
vec_pop(&v, &x)     -> 0             x = 40
```

## CONSTRAINTS

- The tests' allocator can be told to fail any call, poisons freed memory,
  always moves blocks, and counts live allocations.
- `memmove` is allowed.
