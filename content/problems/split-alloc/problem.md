---
title: strlist_split
summary: build a list of heap strings that is either complete or never existed, with nothing leaked
kind: fn
introduces: [error-cleanup]
reviews: [heap, ptr-to-ptr, dynamic-arrays, structs]
rating: 1800
minutes: 30
refs: [malloc]
reading:
  - { title: "Linux kernel coding style: centralized exiting of functions", url: "https://www.kernel.org/doc/html/latest/process/coding-style.html#centralized-exiting-of-functions" }
takeaway: "A function that acquires several resources either succeeds completely or releases everything it acquired: start every owned pointer at NULL, jump to one cleanup path on any failure, and publish the result to the caller only once nothing else can fail."
---

## SYNOPSIS

```c
#include "problem.h"

void *mem_alloc(size_t size);     /* provided: use instead of malloc */
void  mem_free(void *p);          /* provided: use instead of free   */

struct strlist {
    size_t count;   /* number of strings */
    char **items;   /* items[0 .. count-1], then a NULL; or NULL when empty */
};

int  strlist_split(struct strlist *out, const char *s, char sep);
int  strlist_append(struct strlist *l, const char *s);
void strlist_free(struct strlist *l);
```

## DESCRIPTION

A `struct strlist` **owns** an array of strings. Every string `items[i]` is
its own **mem_alloc()** block of exactly `strlen + 1` bytes. `items` is a
**mem_alloc()** block of exactly `count + 1` pointers, the last one NULL. The
one exception is the empty list `{0, NULL}`, which owns nothing.

**strlist_split()** splits *s* at every occurrence of *sep* and stores the
pieces in *\*out*. Empty pieces count: a string with *k* separators always
gives *k* + 1 pieces, so `""` gives one empty string. Whatever *\*out* held
before is ignored and overwritten.

**strlist_append()** adds a copy of *s* to the end of the list *\*l*, which
is either empty `{0, NULL}` or a list built by these functions. Since there's
no `realloc` here, it allocates a new `items` array, moves the pointers
across, and frees the old array.

**strlist_free()** frees every string and the array, and sets *\*l* to
`{0, NULL}`. Freeing an empty list does nothing.

**mem_alloc()** and **mem_free()** behave like **malloc**(3) and
**free**(3). The tests use them to make the first, second, third... call
fail in turn, and check what's left allocated each time.

## RETURN VALUE

**strlist_split()** and **strlist_append()** return 0 on success. If any
allocation fails, they return -1 and must leave **no trace**: nothing they
allocated is still allocated, and *\*out* or *\*l* is exactly as it was
(the list passed to **strlist_append()** is still valid and unchanged).

## EXAMPLES

```
strlist_split(&l, "a,b,c", ',')    -> 0     l = {3, ["a", "b", "c", NULL]}
strlist_split(&l, "a,,b,", ',')    -> 0     l = {4, ["a", "", "b", "", NULL]}
strlist_split(&l, "", ',')         -> 0     l = {1, ["", NULL]}

l = {0, NULL}
strlist_append(&l, "x")            -> 0     l = {1, ["x", NULL]}
strlist_append(&l, "y")            -> 0     l = {2, ["x", "y", NULL]}
strlist_free(&l);                           l = {0, NULL}

mem_alloc set to fail its 3rd call:
strlist_split(&l, "a,b,c", ',')    -> -1    l unchanged, nothing allocated
```

## CONSTRAINTS

- Allocate only with **mem_alloc()** and free only with **mem_free()**.
- After a successful call, the only live blocks are the ones the lists own.
