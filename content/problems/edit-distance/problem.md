---
title: edit_distance
summary: levenshtein distance in one row of scratch memory
kind: fn
reviews: [arrays, bounded-buffers]
rating: 1600
minutes: 20
refs: [string.h]
---

## SYNOPSIS

```c
#include <stddef.h>

size_t edit_distance(const char *a, const char *b, size_t *work, size_t nwork);
```

## DESCRIPTION

**edit_distance()** returns the **Levenshtein distance** between the
NUL-terminated strings *a* and *b*: the minimum number of single-byte edits
that turn *a* into *b*, where an edit is one of

- **insert** one byte,
- **delete** one byte,
- **substitute** one byte for a different byte.

Each edit costs 1. Swapping two adjacent bytes is not a single edit (it costs
2). Strings are compared byte by byte; no character encoding is assumed.

*work* points to *nwork* `size_t` elements of scratch memory that you may use
freely. The caller guarantees

```
nwork >= min(strlen(a), strlen(b)) + 1
```

and in the tests *nwork* is **exactly** that. This is the only scratch memory
you get: do not call **malloc()**, and never touch `work[nwork]` or beyond.

## RETURN VALUE

The distance, between `|strlen(a) - strlen(b)|` and `max(strlen(a), strlen(b))`.

## EXAMPLES

```
edit_distance("kitten", "sitting", w, 7)   -> 3   k->s, e->i, insert g
edit_distance("flaw", "lawn", w, 5)        -> 2   delete f, insert n
edit_distance("", "abc", w, 1)             -> 3
edit_distance("ab", "ba", w, 3)            -> 2
```

## CONSTRAINTS

- Strings may be up to 100000 bytes long, with `strlen(a) * strlen(b)` at
  most a few million, so an O(m * n) time algorithm is expected.
- Extra memory: O(min(m, n)), which is exactly what *work* provides.
- Either argument may be the longer one.
