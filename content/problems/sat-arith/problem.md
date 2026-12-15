---
title: sat_add64
summary: saturating 64-bit add, subtract and multiply with no undefined behaviour
kind: fn
introduces: [undefined-behavior]
reviews: [twos-complement, int-types, conditionals]
rating: 1450
minutes: 20
refs: [twos-complement, stdint.h]
reading:
  - { title: "Chris Lattner: What Every C Programmer Should Know About Undefined Behavior", url: "https://blog.llvm.org/2011/05/what-every-c-programmer-should-know.html" }
  - { title: "John Regehr: A Guide to Undefined Behavior in C and C++", url: "https://blog.regehr.org/archives/213" }
takeaway: "Signed overflow is undefined, so the compiler may assume it never happens: decide whether an operation would overflow using rearranged comparisons that can't overflow, before doing it."
---

## SYNOPSIS

```c
#include <stdint.h>

int64_t sat_add64(int64_t a, int64_t b);
int64_t sat_sub64(int64_t a, int64_t b);
int64_t sat_mul64(int64_t a, int64_t b);
```

## DESCRIPTION

These functions return the exact mathematical result of `a + b`, `a - b` and
`a * b`, **clamped** to the `int64_t` range: a result above `INT64_MAX`
becomes `INT64_MAX`, a result below `INT64_MIN` becomes `INT64_MIN`. Results
that fit are returned unchanged, including `INT64_MIN` itself.

Saturating arithmetic is what DSP code, audio mixers, timers and SIMD
instructions such as `paddsw` use, where wrapping round to the opposite sign
is worse than sticking at the limit.

Your code must never evaluate a signed operation that overflows, **not even
in an intermediate expression whose result you then discard**. In C signed
overflow is undefined behaviour, and the compiler is allowed to assume it
never happens, so "compute it, then check whether it wrapped" does not work.
Note that `-INT64_MIN`, `INT64_MIN / -1` and `INT64_MIN % -1` all overflow.

There is no wider integer type available (`__int128` does not exist on the
target), so you have to detect overflow *before* doing the operation.

## RETURN VALUE

The saturated result.

## EXAMPLES

```
sat_add64(INT64_MAX, 1)          -> INT64_MAX
sat_add64(INT64_MIN, -1)         -> INT64_MIN
sat_add64(INT64_MAX, INT64_MIN)  -> -1
sat_sub64(INT64_MIN, 1)          -> INT64_MIN
sat_sub64(-1, INT64_MIN)         -> INT64_MAX      exact: 2^63 - 1, fits
sat_mul64(1 << 32, 1 << 31)      -> INT64_MAX      2^63 does not fit
sat_mul64(-(1 << 32), 1 << 31)   -> INT64_MIN      -2^63 does
sat_mul64(INT64_MIN, -1)         -> INT64_MAX
```

## CONSTRAINTS

- No floating point, no compiler builtins such as `__builtin_add_overflow`.
- Unsigned arithmetic (`uint64_t`) wraps and is always defined. You may use it.

## NOTES

code-le's compiler currently defines `INT64_MIN` (and `LLONG_MIN`) with an
unsigned type, so `x < INT64_MIN + b` silently becomes an unsigned
comparison. Write the constant as `(-INT64_MAX - 1)`, which is a signed
`int64_t` on every compiler.
