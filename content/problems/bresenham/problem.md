---
title: bresenham
summary: rasterize a line segment with integer-only arithmetic, in every octant
kind: fn
topics: [algorithms, math, integers]
difficulty: 3
minutes: 25
refs: []
---

## SYNOPSIS

```c
#include "problem.h"

struct point {
    int x;
    int y;
};

size_t bresenham(int x0, int y0, int x1, int y1, struct point *out, size_t cap);
```

## DESCRIPTION

**bresenham()** computes the grid cells that approximate the straight line
from `(x0, y0)` to `(x1, y1)`, and writes them to *out* in order, from the
start point to the end point. Both endpoints are included.

Let `adx = |x1 - x0|`, `ady = |y1 - y0|`, `sx = (x1 < x0) ? -1 : +1` and
`sy = (y1 < y0) ? -1 : +1`. The **major axis** is x if `adx >= ady`,
otherwise y. Let `N` be the larger of `adx` and `ady`. The line has exactly
`N + 1` points, one per step `k = 0, 1, ..., N` along the major axis:

```
x-major (adx >= ady):   x_k = x0 + sx * k
                        y_k = y0 + sy * round(k * ady / adx)

y-major (ady >  adx):   y_k = y0 + sy * k
                        x_k = x0 + sx * round(k * adx / ady)
```

where `round(r)` rounds to the nearest integer and **rounds exact halves
up**, i.e. away from the start point and toward the end point. (When
`N == 0` the only point is `(x0, y0)`.)

Because ties round toward the end, swapping the endpoints can select
different cells: `(0,0)->(4,1)` passes through `(2,1)`, but `(4,1)->(0,0)`
passes through `(2,0)`.

At most *cap* points are written. *out* may be NULL when *cap* is 0. Never
write `out[cap]` or beyond.

## RETURN VALUE

The total number of points on the line, `N + 1`, even when it exceeds *cap*.

## EXAMPLES

```
bresenham(0, 0, 5, 2, ...)    -> 6:  (0,0) (1,0) (2,1) (3,1) (4,2) (5,2)
bresenham(0, 0, 4, 1, ...)    -> 5:  (0,0) (1,0) (2,1) (3,1) (4,1)
bresenham(4, 1, 0, 0, ...)    -> 5:  (4,1) (3,1) (2,0) (1,0) (0,0)
bresenham(1, 1, -1, -4, ...)  -> 6:  (1,1) (1,0) (0,-1) (0,-2) (-1,-3) (-1,-4)
bresenham(7, -3, 7, -3, ...)  -> 1:  (7,-3)
```

In the second example, step `k = 2` has `k * ady / adx = 0.5`, an exact tie,
which rounds up to 1.

## CONSTRAINTS

- All coordinates are in `[-1000000, 1000000]`.
- Use **integer arithmetic only**: no floating point. Remember that `int` is
  32 bits here, so `k * ady` can overflow on a long line, while the
  differences of two coordinates cannot.
- Run in O(N) time, with no allocation.
