---
title: binary heap
summary: an array-backed min-priority queue with linear-time heapify
kind: fn
topics: [data-structures, algorithms]
difficulty: 3
minutes: 20
refs: []
---

## SYNOPSIS

```c
#include "problem.h"

struct pq_item { int32_t prio; int32_t value; };

struct pq {
    struct pq_item *a;   /* a[0] .. a[len - 1] hold the heap */
    size_t len;          /* items in the heap */
    size_t cap;          /* slots available in a */
};

void pq_heapify(struct pq *q, struct pq_item *items, size_t n, size_t cap);
bool pq_push(struct pq *q, int32_t prio, int32_t value);
bool pq_peek(const struct pq *q, struct pq_item *out);
bool pq_pop(struct pq *q, struct pq_item *out);
```

## DESCRIPTION

A priority queue of `(prio, value)` items in which the item with the
**smallest** `prio` comes out first. It is a **binary min-heap** in the
standard array layout, and the tests inspect that layout directly:

- the children of `a[i]` are `a[2*i + 1]` and `a[2*i + 2]` (when `< len`),
- **heap property**: every item's `prio` is `<=` the `prio` of its children,
  so `a[0]` is a minimum.

Among items with equal `prio`, any one may come out first: the queue does not
need to be stable.

**pq_heapify()** turns the array *items*, which holds *n* items in arbitrary
order and has room for *cap* items in total (`n <= cap`), into a heap **in
place**, and points *q* at it: afterwards `q->a == items`, `q->len == n` and
`q->cap == cap`. It must run in **O(n)** time. *n* may be 0, and *items* is
never NULL.

**pq_push()** adds an item. It returns **false**, and changes nothing, if the
heap already holds *cap* items.

**pq_peek()** copies a minimum item to *\*out* without removing it.
**pq_pop()** copies a minimum item to *\*out* and removes it. Both return
**false**, and leave *\*out* untouched, when the heap is empty.

The heap property must hold after every call. Items in `a[len]` and beyond
are not part of the heap and may hold anything.

## RETURN VALUE

**pq_push()**, **pq_peek()** and **pq_pop()** return true on success, false
when full or empty as described.

## EXAMPLES

```
items = {(5,50) (3,30) (8,80) (1,10)}, n = 4, cap = 8
pq_heapify(&q, items, 4, 8)   -> items[0] is (1,10)
pq_pop(&q, &it)               -> (1,10)
pq_push(&q, 2, 20)
pq_pop(&q, &it)               -> (2,20)
pq_pop -> (3,30), pq_pop -> (5,50), pq_pop -> (8,80), pq_pop -> false
```

## CONSTRAINTS

- `n`, `cap <= 500000`. Priorities are any `int32_t`, including
  `INT32_MIN` and `INT32_MAX`.
- No allocation: use only the array you are given.
