---
title: divmod
summary: functions that hand back more than one result, through pointers
kind: fn
introduces: [pointers]
reviews: [int-division, arrays, conditionals]
rating: 1100
minutes: 20
refs: [pointers]
reading:
  - { title: "Beej's Guide to C: pointers, cower in fear!", url: "https://beej.us/guide/bgc/html/split/pointers.html" }
takeaway: "A pointer is the address of a variable: passing &x lets a function write to the caller's x, and an output pointer that may be NULL must be checked before every write."
---

## SYNOPSIS

```c
#include <stddef.h>

void swap(int *a, int *b);
int  divmod(int a, int b, int *q, int *r);
void minmax(const int *v, size_t n, int *min, int *max);
```

## DESCRIPTION

**swap()** exchanges the values of the two `int`s that *a* and *b* point to.
*a* and *b* may point to the same `int`.

**divmod()** divides *a* by *b* with **floor** semantics, the same as
`floor_div` and `floor_mod` from earlier: it stores ⌊*a* / *b*⌋ in `*q` and
`a - b * (*q)` in `*r`. It returns 0 on success. It returns -1 **without
storing anything** if *b* is 0, or if *a* is `INT_MIN` and *b* is -1 (the
quotient doesn't fit in an `int`). Either of *q* and *r* may be NULL, meaning
the caller doesn't want that result. Then it simply isn't stored.

**minmax()** finds the smallest and largest of the *n* values
`v[0] .. v[n-1]` and stores them in `*min` and `*max`. Either of *min* and
*max* may be NULL. If *n* is 0, nothing is stored at all (and *v* may be
NULL).

## RETURN VALUE

**divmod()** returns 0 or -1 as described.

## EXAMPLES

```
int x = 1, y = 2;
swap(&x, &y);                      x == 2, y == 1

int q, r;
divmod(-7, 2, &q, &r)    -> 0      q == -4, r == 1
divmod(7, 0, &q, &r)     -> -1     q and r unchanged
divmod(9, 4, NULL, &r)   -> 0      r == 1

int v[] = {4, -2, 9};
minmax(v, 3, &lo, &hi);            lo == -2, hi == 9
minmax(v, 3, NULL, &hi);           hi == 9
```

## CONSTRAINTS

- No global variables. Results leave the functions only through the
  pointers.
