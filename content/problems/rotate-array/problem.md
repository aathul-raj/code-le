---
title: rotate
summary: rotate an array in place by any signed amount in linear time
kind: fn
reviews: [arrays, pointer-arith, int-division]
rating: 1300
minutes: 15
refs: [twos-complement, stdint.h]
---

## SYNOPSIS

```c
#include <stddef.h>
#include <stdint.h>

void rotate(int *a, size_t n, int64_t k);
```

## DESCRIPTION

**rotate()** rotates the *n* elements of *a* to the right by *k* positions,
in place. The element at index `i` moves to index `(i + k) mod n`, where
`mod` is the mathematical modulus (always in `[0, n)`). Elements that fall
off the end reappear at the front.

A negative *k* therefore rotates left, and any *k* that is a multiple of *n*
leaves the array unchanged. *k* may be any `int64_t` value, including
`INT64_MIN`, and may be far larger in magnitude than *n*.

If *n* is 0, **rotate()** does nothing, and *a* may be NULL.

## EXAMPLES

```
a = {1, 2, 3, 4, 5, 6, 7}
rotate(a, 7, 3)     -> {5, 6, 7, 1, 2, 3, 4}
rotate(a, 7, -2)    -> {3, 4, 5, 6, 7, 1, 2}
rotate(a, 7, 10)    -> {5, 6, 7, 1, 2, 3, 4}   (10 mod 7 = 3)
rotate(a, 7, -10)   -> {4, 5, 6, 7, 1, 2, 3}   (-10 mod 7 = 4)
rotate(a, 7, 14)    -> unchanged
```

## CONSTRAINTS

- O(n) time and O(1) extra space: no `malloc`, no temporary array whose size
  depends on *n*.
- Do not read or write outside `a[0 .. n-1]`.
- Note that `-k` is undefined for `k == INT64_MIN`, and that C's `%` can
  return a negative result.
