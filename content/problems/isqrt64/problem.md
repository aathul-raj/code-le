---
title: isqrt64
summary: exact integer square root of any 64-bit unsigned value
kind: fn
reviews: [int-types, undefined-behavior, loops]
rating: 1450
minutes: 15
refs: [ieee754, bitwise-ops, stdint.h]
---

## SYNOPSIS

```c
#include <stdint.h>

uint32_t isqrt64(uint64_t n);
```

## DESCRIPTION

**isqrt64()** returns the integer square root of *n*: the largest *r* such
that `r * r <= n`. Equivalently, `floor(sqrt(n))` computed exactly.

The result always fits in 32 bits: `isqrt64(UINT64_MAX)` is `0xffffffff`.

The answer must be exact for **every** `uint64_t`, including values just
below a perfect square, where `(k*k - 1)` must give `k - 1`, not *k*.

## RETURN VALUE

The integer square root of *n*.

## EXAMPLES

```
isqrt64(0)                      -> 0
isqrt64(15)                     -> 3
isqrt64(16)                     -> 4
isqrt64(1000000)                -> 1000
isqrt64(18446744073709551615)   -> 4294967295
isqrt64(18446744065119617024)   -> 4294967294   (= 4294967295^2 - 1)
```

## CONSTRAINTS

- No floating point and no `<math.h>`. `(uint32_t)sqrt((double)n)` is wrong
  for large *n*: a `double` has 53 bits of precision, so converting *n* rounds
  it, and the hidden tests contain values where that rounding crosses a
  perfect square.
- Must run in O(64) steps or better; no counting up from 0.
- No undefined behaviour: careful with `r * r` and `(r + 1) * (r + 1)` when *r*
  is near 2^32.
