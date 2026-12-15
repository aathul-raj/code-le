---
title: isort
summary: a stable sort and a binary search that work on arrays of any type, through comparison callbacks
kind: fn
introduces: [function-pointers]
reviews: [bytes, pointer-arith, structs, int-types]
rating: 1850
minutes: 25
refs: []
reading:
  - { title: "cppreference: qsort", url: "https://en.cppreference.com/w/c/algorithm/qsort" }
  - { title: "Beej's Guide to C: pointers to functions", url: "https://beej.us/guide/bgc/html/split/pointers-iii-pointers-to-pointers-and-more.html#pointers-to-functions" }
takeaway: "Generic C code takes a void * base, an element size and a function pointer: element i is at (char *)base + i * size, and only the callback knows what the bytes mean."
---

## SYNOPSIS

```c
#include <stddef.h>

typedef int (*cmp_fn)(const void *a, const void *b);

void  isort(void *base, size_t n, size_t size, cmp_fn cmp);
void *bsearch_first(const void *key, const void *base, size_t n, size_t size, cmp_fn cmp);
```

## DESCRIPTION

Both functions work on an array of *n* elements, each *size* bytes, starting
at *base*. They don't know the element type. Only the callback *cmp* does:
`cmp(a, b)` returns a negative number, zero, or a positive number when the
element at *a* is less than, equal to, or greater than the element at *b*,
just like the comparators for **qsort**(3).

**isort()** sorts the array into ascending order with **insertion sort**,
and the sort must be **stable**: elements that compare equal keep their
original relative order. *size* is between 1 and 256.

**bsearch_first()** searches an array that is already sorted by *cmp* for
*key*, and returns a pointer to the **first** element that compares equal
to it, or NULL if there's none. It calls `cmp(key, element)`, with the key
always as the first argument, and must take O(log *n*) comparisons even when
many elements are equal.

## RETURN VALUE

**bsearch_first()** returns a pointer into the array, or NULL.

## EXAMPLES

```
int v[] = {3, 1, 2};
isort(v, 3, sizeof v[0], cmp_int)                    v = {1, 2, 3}

struct p { int age; char name[8]; } ps[] = {{30, "ann"}, {25, "bob"}, {30, "cy"}, {25, "di"}};
isort(ps, 4, sizeof ps[0], by_age)                   bob 25, di 25, ann 30, cy 30   (stable)

int w[] = {1, 2, 2, 2, 5};  int k = 2;
bsearch_first(&k, w, 5, sizeof w[0], cmp_int)       -> &w[1]
```

## CONSTRAINTS

- Don't call **qsort**(3) or **bsearch**(3).
- Don't allocate. Elements are at most 256 bytes, so a local buffer can hold
  one, or you can swap byte by byte.
