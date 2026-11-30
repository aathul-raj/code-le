---
title: topo_sort
summary: lexicographically smallest topological order, or report a cycle
kind: fn
topics: [algorithms, data-structures]
difficulty: 4
minutes: 25
refs: [malloc]
---

## SYNOPSIS

```c
#include "problem.h"

#define TOPO_MAX_N 1000
#define TOPO_MAX_M 20000

struct edge { int from; int to; };   /* from must come before to */

int topo_sort(int n, const struct edge *e, int m, int *order);
```

## DESCRIPTION

A build system has *n* tasks numbered `0` to `n - 1`, and *m* dependency
edges `e[0]` .. `e[m - 1]`. Edge `{from, to}` means task *from* must run
before task *to*.

**topo_sort()** writes to `order[0]` .. `order[n - 1]` a **topological
order**: every task appears exactly once, and for every edge, *from* appears
before *to*.

Usually many orders are valid. Return the **lexicographically smallest**
one: compared position by position, the first position where two valid
orders differ must hold the smaller task number in yours. Equivalently, at
each step run the smallest-numbered task whose prerequisites have all run.

The edge list may contain **duplicate edges** (they mean the same as one
copy) and edges can appear in any order. A **self-loop** `{v, v}` can never
be satisfied.

If no topological order exists because the edges contain a cycle, return
-1. The contents of *order* are then unspecified, but you must still not
write beyond `order[n - 1]`.

## RETURN VALUE

*n* on success, or -1 if the graph has a cycle.

## EXAMPLES

```
n = 6, edges 5->2 5->0 4->0 4->1 2->3 3->1
    -> 6, order = 4 5 0 2 3 1

n = 3, edges 2->0
    -> 3, order = 1 2 0

n = 3, edges 0->1 1->2 2->0
    -> -1

n = 4, no edges
    -> 4, order = 0 1 2 3
```

## CONSTRAINTS

- `0 <= n <= TOPO_MAX_N`, `0 <= m <= TOPO_MAX_M`, and every endpoint is in
  `[0, n)`. *e* may be NULL when `m == 0`, and *order* when `n == 0`.
- O(n^2 + m) or O((n + m) log n) time is comfortably fast enough.
- You may use **malloc()** (and must **free()**), or fixed-size local or
  static arrays sized by the limits above. If you use static arrays, reset
  them on every call: the function is called many times per test.
