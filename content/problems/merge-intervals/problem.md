---
title: merge_intervals
summary: sort and merge overlapping closed intervals in place
kind: fn
reviews: [function-pointers, structs]
rating: 1500
minutes: 15
refs: [qsort, twos-complement]
---

## SYNOPSIS

```c
#include "problem.h"

struct interval {
    int lo;
    int hi;
};

size_t merge_intervals(struct interval *v, size_t n);
```

## DESCRIPTION

*v* points to *n* closed intervals `[lo, hi]` in any order. Every interval
satisfies `lo <= hi`. Endpoints may be **any** `int`, from `INT_MIN` to
`INT_MAX`.

**merge_intervals()** rewrites the array in place so that its first *k*
entries are the union of the input intervals, written as disjoint intervals
sorted by ascending `lo`, and returns *k*.

Two intervals are merged when they **share at least one integer**, that is
when the later one's `lo` is `<=` the earlier one's running `hi`. Intervals
that merely sit next to each other, such as `[1, 2]` and `[3, 4]`, are **not**
merged. An interval contained in another one disappears into it.

Entries `v[k]` through `v[n - 1]` may hold anything afterwards. Do not touch
memory outside `v[0]` .. `v[n - 1]`.

## RETURN VALUE

The number of merged intervals *k*, with `0 <= k <= n`. For `n == 0` it
returns 0 (and *v* may be NULL).

## EXAMPLES

```
[1,3] [8,10] [2,6] [15,18]   -> 3: [1,6] [8,10] [15,18]
[1,4] [4,5]                  -> 1: [1,5]        (they share 4)
[1,2] [3,4]                  -> 2: [1,2] [3,4]  (adjacent, not shared)
[1,10] [2,3]                 -> 1: [1,10]
```

## CONSTRAINTS

- Use **qsort()** from `<stdlib.h>` (or any sort you like). `n <= 100000`.
- No allocation is needed.
- Every `int` endpoint must work, including `INT_MIN` and `INT_MAX`.

## NOTES

The hidden tests include intervals whose endpoints are far apart in sign,
such as `[-2000000000, -1999999999]` next to `[2000000000, 2000000000]`.
