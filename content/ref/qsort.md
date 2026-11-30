---
title: qsort(3)
summary: sort an array with a caller-supplied comparison function
---

## SYNOPSIS

```c
#include <stdlib.h>

void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *));
```

## DESCRIPTION

**qsort()** sorts an array of *nmemb* elements, each *size* bytes, starting at
*base*, into ascending order as defined by *compar*. It sorts in place and
returns nothing.

*compar* is called with pointers to two elements of the array. It must return
an integer **less than, equal to, or greater than zero** if the first element
is respectively less than, equal to, or greater than the second.

The sort is **not stable**: elements that compare equal may end up in any
relative order. If you need a deterministic order, break ties in the
comparator (for example on a second field).

`nmemb` may be 0, in which case *compar* is never called.

## COMPARATOR RULES

The comparator must describe a **consistent total order** for the whole call:

- `compar(a, a) == 0`
- the sign of `compar(a, b)` is the opposite of the sign of `compar(b, a)`
- if `compar(a, b) < 0` and `compar(b, c) < 0` then `compar(a, c) < 0`
- it returns the same answer every time it is asked about the same pair

If any of these fail, the resulting order is unspecified, and some
implementations can read outside the array.

The arguments are `const void *`. Convert them to pointers of the element type
before dereferencing:

```c
static int cmp_int(const void *pa, const void *pb)
{
    int a = *(const int *)pa, b = *(const int *)pb;
    return (a > b) - (a < b);
}

qsort(arr, n, sizeof arr[0], cmp_int);
```

For an array of structs, cast to `const struct T *`. For an array of strings
(`char *arr[]`), each element is a `char *`, so the argument is a
`char *const *`:

```c
static int cmp_str(const void *pa, const void *pb)
{
    return strcmp(*(char *const *)pa, *(char *const *)pb);
}
```

## PITFALLS

**Subtraction overflows.** `return a - b;` is a popular comparator, and it is
wrong for `int`. When `a` and `b` have opposite signs and large magnitudes,
`a - b` does not fit in an `int`: signed overflow is undefined behaviour, and
in practice it wraps and returns the wrong sign. For example,
`2000000000 - (-2000000000)` wraps to `-294967296`. Use
`(a > b) - (a < b)`, or explicit `if` comparisons, instead.

**Narrowing.** Returning `(int)(x - y)` for `int64_t`, `size_t` or `double`
values truncates or rounds: `0.5 - 0.2` becomes `0`. Compare, do not
subtract and cast.

**Unsigned subtraction never goes negative.** `size_t a - b` wraps to a large
positive number when `a < b`; converted to `int` it may have either sign.

## COMPLEXITY

Typical implementations take O(n log n) comparisons on average. The C standard
guarantees neither a complexity nor which algorithm is used.

## SEE ALSO

bsearch(3), which searches a sorted array using the same comparator shape.
