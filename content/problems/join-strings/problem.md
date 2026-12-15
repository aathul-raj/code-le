---
title: str_join
summary: build new strings on the heap, sized exactly, and hand ownership to the caller
kind: fn
introduces: [heap]
reviews: [strings, bounded-buffers, conversions, const]
rating: 1650
minutes: 25
refs: [malloc, string.h]
reading:
  - { title: "Beej's Guide to C: manual memory allocation", url: "https://beej.us/guide/bgc/html/split/manual-memory-allocation.html" }
takeaway: "Memory from malloc lives until someone frees it, so every allocating function documents who owns the result; size it exactly (+1 for the NUL), check the size computation for overflow, and check the result for NULL."
---

## SYNOPSIS

```c
#include "problem.h"

void *mem_alloc(size_t size);     /* provided: use instead of malloc */
void  mem_free(void *p);          /* provided: use instead of free   */

char *str_dup(const char *s);
char *str_join(const char *const *parts, size_t n, const char *sep);
char *str_repeat(const char *s, size_t times);
```

## DESCRIPTION

Each function returns a **new** NUL-terminated string allocated with
**mem_alloc()**, which the **caller owns** and will release with
**mem_free()**. Allocate exactly the bytes the result needs, its length
plus one, with a single call. If **mem_alloc()** returns NULL, return NULL.

**mem_alloc()** and **mem_free()** are provided by the tests and behave like
**malloc**(3) and **free**(3). They also detect writes past the end of a
block, and the tests use them to make allocations fail on purpose.

**str_dup()** returns a copy of *s*.

**str_join()** returns the *n* strings `parts[0] .. parts[n-1]`
concatenated, with *sep* between each pair (not before the first or after the
last). With *n* = 0 it returns an empty string. The type
`const char *const *` means: a pointer to read-only pointers to read-only
chars. You may read the array and the strings, but change neither.

**str_repeat()** returns *s* repeated *times* times. If the size of the
result would not fit in a `size_t`, it returns NULL **without calling
mem_alloc()**.

## RETURN VALUE

A new string owned by the caller, or NULL on failure.

## EXAMPLES

```
str_dup("hi")                                  -> "hi"      (3 bytes allocated)
str_join({"a", "b", "c"}, 3, ", ")             -> "a, b, c"
str_join({"one"}, 1, "-")                      -> "one"
str_join(NULL, 0, "-")                         -> ""
str_repeat("ab", 3)                            -> "ababab"
str_repeat("ab", 0)                            -> ""
str_repeat("abc", SIZE_MAX / 3 + 1)            -> NULL      (size overflows)
```

## CONSTRAINTS

- One **mem_alloc()** call per returned string, of exactly the right size.
- Never return memory that isn't from **mem_alloc()**: no string literals,
  no static buffers, no local arrays.
- Nothing may be leaked when a function fails.
