---
title: flood_fill
summary: paint-bucket fill of a 4-connected region without deep recursion
kind: fn
topics: [algorithms, data-structures]
difficulty: 2
minutes: 15
refs: [malloc]
---

## SYNOPSIS

```c
#include <stddef.h>

size_t flood_fill(char *grid, int w, int h, int x, int y, char fill);
```

## DESCRIPTION

*grid* is a *w* by *h* array of `char` stored row by row, with no separators
or terminators: cell `(x, y)` is `grid[y * w + x]`, for `0 <= x < w` and
`0 <= y < h`.

**flood_fill()** works like a paint-bucket tool. Let *old* be the char at
`(x, y)`. Every cell that holds *old* and can be reached from `(x, y)` by
moving **up, down, left or right** (never diagonally) through cells that hold
*old* is overwritten with *fill*. No other cell changes.

If `(x, y)` lies outside the grid, or *w* or *h* is not positive, nothing
happens. If *old* already equals *fill*, nothing happens.

## RETURN VALUE

The number of cells that were changed, or 0 when nothing happens.

## EXAMPLES

```
grid (6 x 4)    flood_fill(g, 6, 4, 0, 0, 'o')   flood_fill(g, 6, 4, 3, 2, 'o')
..#...          oo#...    returns 3              ..#ooo    returns 13
.##.#.          o##.#.                           .##o#o
#...#.          #...#.                           #ooo#o
....##          ....##                           oooo##
```

## CONSTRAINTS

- `w * h <= 1000000`. Regions can be that large, and can be a single winding
  corridor hundreds of thousands of cells long.
- The call stack is small. A recursion that goes one level deeper per cell
  will overflow it on large regions. Keep pending cells in your own data
  structure instead; you may use **malloc()** and must **free()** what you
  allocate.
- Do not write outside `grid[0]` .. `grid[w * h - 1]`.
