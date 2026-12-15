---
title: less_than
summary: five small functions, each one a trap set by C's integer conversion rules
kind: fn
introduces: [int-types, conversions]
reviews: [arrays, pointers, int-division]
rating: 1350
minutes: 25
refs: [stdint.h, twos-complement]
reading:
  - { title: "cppreference: implicit conversions (usual arithmetic conversions)", url: "https://en.cppreference.com/w/c/language/conversion" }
  - { title: "SEI CERT C: INT02-C. Understand integer conversion rules", url: "https://wiki.sei.cmu.edu/confluence/display/c/INT02-C.+Understand+integer+conversion+rules" }
takeaway: "The type of an arithmetic expression is decided by its operands, after promotion and the usual conversions, never by the variable you store the result in: widen or convert an operand before the operation, not the result after it."
---

## SYNOPSIS

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

int64_t  seconds_in_years(int32_t years);
uint64_t mul_u32(uint32_t a, uint32_t b);
bool     less_than(int32_t a, uint32_t b);
uint32_t avg_u32(uint32_t a, uint32_t b);
size_t   last_index_of(const int32_t *v, size_t n, int32_t x);
```

## DESCRIPTION

Each function is one or two lines long when it's right. The obvious
one-liner is wrong in each case, for a reason the lesson explains.

**seconds_in_years()** returns `years * 365 * 24 * 60 * 60`, the number of
seconds in that many 365-day years, for *years* from 0 to 10000.

**mul_u32()** returns the exact product of *a* and *b*.

**less_than()** returns true if *a* is **mathematically** less than *b*.
For example -1 is less than 0.

**avg_u32()** returns the average of *a* and *b*, rounded down:
⌊(*a* + *b*) / 2⌋, computed exactly, for every pair of `uint32_t` values.

**last_index_of()** returns the index of the **last** element of
`v[0] .. v[n-1]` equal to *x*, or *n* if there is none. When *n* is 0, *v*
may be NULL and must not be read.

## RETURN VALUE

As described.

## EXAMPLES

```
seconds_in_years(1)              -> 31536000
seconds_in_years(100)            -> 3153600000          (doesn't fit in 32 bits)
mul_u32(4000000000, 2)           -> 8000000000
less_than(-1, 0)                 -> true
less_than(5, 5)                  -> false
avg_u32(4000000000, 4000000002)  -> 4000000001
last_index_of({7, 3, 7}, 3, 7)   -> 2
last_index_of({7, 3, 7}, 3, 9)   -> 3                    (not found: n)
```

## CONSTRAINTS

- No floating point.
