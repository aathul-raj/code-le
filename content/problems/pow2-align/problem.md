---
title: round_up_pow2
summary: power-of-two tests, rounding and address alignment that never wrap
kind: fn
topics: [bits, integers, memory]
difficulty: 1
minutes: 12
refs: [bitwise-ops, alignment, stdint.h]
---

## SYNOPSIS

```c
#include <stdbool.h>
#include <stdint.h>

bool is_pow2(uint32_t x);
uint32_t round_up_pow2(uint32_t x);
bool align_up(uintptr_t addr, uintptr_t align, uintptr_t *out);
```

## DESCRIPTION

Allocators, hash tables and ring buffers lean on these three helpers.

**is_pow2()** returns true if *x* is a power of two (1, 2, 4, ...,
`0x80000000`), false otherwise. **0 is not a power of two.**

**round_up_pow2()** returns the smallest power of two that is **greater than
or equal to** *x*. Powers of two map to themselves. Two inputs need a defined
answer:

- `round_up_pow2(0)` returns **1** (the smallest power of two is >= 0).
- If *x* > `0x80000000`, no `uint32_t` power of two is large enough, and the
  function returns **0**.

**align_up()** rounds the address *addr* up to the next multiple of *align*,
stores it in *\*out* and returns true. If *addr* is already a multiple, it is
stored unchanged. It returns false, without writing *\*out*, if:

- *align* is not a power of two (including 0), or
- the aligned address would exceed `UINTPTR_MAX`, i.e. the rounding would
  wrap around.

`uintptr_t` is 32 bits on code-le's target and 64 bits on most hosts; the
function must work for either width.

## RETURN VALUE

As described above.

## EXAMPLES

```
is_pow2(64)                 -> true
is_pow2(0)                  -> false
round_up_pow2(5)            -> 8
round_up_pow2(64)           -> 64
round_up_pow2(0)            -> 1
round_up_pow2(0x80000001)   -> 0
align_up(13, 8, &a)         -> true,  a = 16
align_up(16, 8, &a)         -> true,  a = 16
align_up(13, 12, &a)        -> false  (12 is not a power of two)
align_up(UINTPTR_MAX - 2, 4, &a)  -> false  (would wrap)
```

## CONSTRAINTS

- No loops over every candidate value. Constant time, or a loop over the bit
  positions, is expected.
- No compiler builtins (`__builtin_clz` and friends).
