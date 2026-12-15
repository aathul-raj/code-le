### Lifetimes come in groups

Most allocations in a real program aren't independent. Everything allocated
while handling one request, compiling one function or rendering one frame
dies at the same moment, when that unit of work ends. Freeing each object
individually is slow, and it's where leaks, double frees and use-after-free
come from. An **arena** (also called a region or bump allocator) serves that
pattern directly: allocate from one big block, then free **everything at
once**.

```
base                     used                      cap
 |                        |                         |
 v                        v                         v
 [ a ][pad][  b  ][ c ]   [        free             ]
```

Allocation is "round `used` up to the alignment, hand out the bytes there,
advance `used`": a few instructions, with no per-object header and no free
list. Freeing everything is `used = 0`. Saving `used` (a **mark**) and
restoring it later frees everything allocated since, which makes nested
temporary scopes nearly free.

### Alignment is about addresses

The struct-layout problem aligned **offsets** inside a struct, which itself
starts aligned. An arena's buffer can start **anywhere**: if `base` is at an
odd address, offset 0 isn't 8-aligned. So round the **address**, not the
offset. Convert the pointer to `uintptr_t` (from `<stdint.h>`, an integer as
wide as a pointer), compute on the integer, and apply the result as a byte
count to the original pointer:

```c
#include <stdint.h>

/* Bytes to skip from p so the result is a multiple of a (a power of two). */
size_t pad_for(const void *p, size_t a)
{
    uintptr_t addr = (uintptr_t)p;
    return (size_t)((0 - addr) & (a - 1));
}

unsigned char *aligned = p + pad_for(p, 16);   /* stays a real pointer into the buffer */
```

Why `(0 - addr) & (a - 1)`? `0 - addr` wraps around (unsigned), and its low
bits are exactly the distance from `addr` up to the next multiple of *a*.
That's 0 if `addr` is already aligned. For `addr = 0x1003`, `a = 8`: the low
three bits of `-0x1003` are `101` = 5, and `0x1003 + 5 = 0x1008`. Prefer this
to `(addr + a - 1) & ~(a - 1)`, which can overflow near the top of memory.

Power-of-two test, as in the ring buffer: `a != 0 && (a & (a - 1)) == 0`.

### Fit checks that can't overflow

`used + pad + size <= cap` looks right, but a huge *size* makes the sum
**wrap** to something small, which then "fits": a classic heap-overflow bug.
Compare against what's left instead, where nothing can wrap:

```c
size_t left = cap - used;                 /* the invariant used <= cap makes this safe */
if (pad > left || size > left - pad)
    return NULL;                          /* doesn't fit, and nothing changed */
```

### Scopes

A mark is just a saved value of `used`. Releasing to a mark sets `used`
back to it, which is valid only if the mark isn't **ahead** of the current
position. A mark from a scope that was already released is stale. Real
arena libraries hand out marks in a strict stack order (like the call
stack), which is exactly how temporary allocations inside a function call
want to behave.
