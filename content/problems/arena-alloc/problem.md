---
title: arena_alloc
summary: a bump allocator over a caller buffer with alignment and scoped release
kind: fn
introduces: [arenas]
reviews: [bitwise, int-types, bytes, layout]
rating: 2100
minutes: 25
refs: [alignment, pointers, stdint.h]
reading:
  - { title: "Ryan Fleury: Untangling Lifetimes: The Arena Allocator", url: "https://www.rfleury.com/p/untangling-lifetimes-the-arena-allocator" }
takeaway: "Group allocations that die together into an arena: allocation is aligning an address and bumping an offset, and freeing a whole scope is restoring one saved offset."
---

## SYNOPSIS

```c
#include "problem.h"

typedef struct {
    unsigned char *base; /* start of the caller's buffer */
    size_t cap;          /* size of the buffer in bytes */
    size_t used;         /* bytes consumed from base, including padding */
} Arena;

typedef size_t ArenaMark;

void      arena_init(Arena *a, void *buf, size_t cap);
void     *arena_alloc(Arena *a, size_t size, size_t align);
void      arena_reset(Arena *a);
ArenaMark arena_mark(const Arena *a);
void      arena_release(Arena *a, ArenaMark m);
```

## DESCRIPTION

An arena hands out memory from one buffer by bumping an offset. Nothing is
freed individually; instead the whole arena, or everything allocated after a
saved mark, is released at once.

**arena_init()** makes *a* manage the *cap* bytes starting at *buf*. Sets
`base = buf`, `cap = cap`, `used = 0`. *buf* may have **any alignment**, even
an odd address. *buf* may be NULL only when *cap* is 0.

**arena_alloc()** reserves *size* bytes whose **address** is a multiple of
*align*. Let `p` be the lowest address at or after `base + used` such that
`(uintptr_t)p % align == 0`. If the block `[p, p + size)` lies entirely inside
`[base, base + cap)`, set `used` to `(p - base) + size` and return `p`.
Otherwise return NULL. The padding bytes between the old `base + used` and `p`
are simply skipped.

**arena_reset()** sets `used` back to 0, releasing everything.

**arena_mark()** returns the current value of `used`.

**arena_release()** sets `used` to *m*, releasing every allocation made since
**arena_mark()** returned *m*. If *m* is greater than the current `used`
(the mark is stale, because an outer mark has already been released or the
arena was reset), **arena_release()** does nothing.

Alignment is about the absolute address, not the offset from *base*. If
*base* is odd, an 8-byte-aligned block cannot start at offset 0.

## RETURN VALUE

**arena_alloc()** returns the block, or NULL when *align* is not a power of
two (0 is not), when *size* is 0, or when the block does not fit. **A failed
call leaves the arena completely unchanged.**

## EXAMPLES

```
static unsigned char buf[64];      /* suppose buf is at address 0x1000 */
arena_init(&a, buf, 64);
arena_alloc(&a, 3, 1)    -> 0x1000          used = 3
arena_alloc(&a, 8, 8)    -> 0x1008          used = 16  (5 bytes of padding)
m = arena_mark(&a)       -> 16
arena_alloc(&a, 48, 4)   -> 0x1010          used = 64  (exact fit)
arena_alloc(&a, 1, 1)    -> NULL            full
arena_release(&a, m)                        used = 16
arena_alloc(&a, 4, 3)    -> NULL            3 is not a power of two

arena_init(&a, (char *)0x2001, 32);
arena_alloc(&a, 4, 4)    -> 0x2004          used = 7
```

## CONSTRAINTS

- No allocation and no libc calls are needed. Do not touch bytes outside
  `[base, base + cap)`.
- Every `size_t` value of *size* and *align* must be handled without
  arithmetic overflow, including `SIZE_MAX`.
- Pointers are 32 bits on the wasm target and 64 bits on the host. Convert
  to `uintptr_t` for alignment math; never assume a pointer size.
