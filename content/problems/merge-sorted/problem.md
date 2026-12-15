---
title: merge
summary: merge two sorted arrays into one, then squeeze out the duplicates in place
kind: fn
introduces: [arrays]
reviews: [loops, conditionals, functions]
rating: 850
minutes: 20
refs: []
reading:
  - { title: "Beej's Guide to C: arrays", url: "https://beej.us/guide/bgc/html/split/arrays.html" }
takeaway: "An array is just n values side by side, and C never checks an index: every array you pass needs its length next to it, and every index you write needs a reason to be below that length."
---

## SYNOPSIS

```c
#include <stddef.h>

size_t merge(const int a[], size_t na, const int b[], size_t nb, int out[]);
size_t unique(int a[], size_t n);
```

## DESCRIPTION

**merge()** takes two arrays that are each sorted in non-decreasing order:
*a* with *na* elements and *b* with *nb* elements. It writes all
`na + nb` elements, in non-decreasing order, to `out[0] .. out[na + nb - 1]`,
and returns `na + nb`. When an element of *a* equals one of *b*, the one from
*a* goes first. *out* has room for exactly `na + nb` elements. Never write
beyond that. Either input may be empty (length 0).

**unique()** takes an array *a* of *n* elements sorted in non-decreasing
order, and removes repeated values **in place**: afterwards
`a[0] .. a[k - 1]` hold each distinct value once, in increasing order, and
the function returns *k*. What's left in `a[k] .. a[n - 1]` doesn't matter.

## RETURN VALUE

**merge()** returns `na + nb`. **unique()** returns the number of distinct
values.

## EXAMPLES

```
a = {1, 4, 9}, b = {2, 4, 5, 10}
merge(a, 3, b, 4, out)   -> 7     out = {1, 2, 4, 4, 5, 9, 10}

a = {1, 1, 2, 3, 3, 3, 7}
unique(a, 7)             -> 4     a starts with {1, 2, 3, 7}

merge(a, 0, b, 0, out)   -> 0     nothing written
```

## CONSTRAINTS

- One pass: O(na + nb) for **merge()**, O(n) for **unique()**. No sorting
  and no second array.
- Values can be any `int`, negative ones included.
