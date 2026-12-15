---
title: my_memmove
summary: copy bytes between possibly overlapping regions, without a temporary buffer
kind: fn
introduces: [bytes]
reviews: [pointer-arith, pointers]
rating: 1300
minutes: 15
refs: [pointers, stdint.h]
reading:
  - { title: "cppreference: memmove", url: "https://en.cppreference.com/w/c/string/byte/memmove" }
takeaway: "Any object is a sequence of bytes you can reach through an unsigned char *; when source and destination overlap, copy in the direction that reads each byte before overwriting it."
---

## SYNOPSIS

```c
#include <stddef.h>

void *my_memmove(void *dst, const void *src, size_t n);
```

## DESCRIPTION

**my_memmove()** copies *n* bytes from *src* to *dst*. The two regions may
overlap in either direction. The result must be as if the *n* source bytes
were first copied to a temporary buffer and then from that buffer to *dst*:
every destination byte receives the **original** value of the corresponding
source byte.

*dst* and *src* may also point into completely unrelated objects (two
different arrays, a stack buffer and a heap block), or be equal.

When *n* is 0, nothing is read or written. *dst* and *src* are always valid
pointers, even then.

## RETURN VALUE

Returns *dst*.

## EXAMPLES

```
char s[] = "abcdefgh";
my_memmove(s + 2, s, 5)    -> s = "ababcdeh"   (dst after src)
my_memmove(s, s + 3, 5)    -> s = "bcdehdeh"   (continuing: dst before src)
my_memmove(s, s, 8)        -> unchanged
```

## CONSTRAINTS

- No `memmove`, `memcpy`, `malloc`, or any temporary buffer: copy in place.
- Write only `dst[0 .. n-1]`; read only `src[0 .. n-1]`.
- The relational operators `<`, `>`, `<=`, `>=` on pointers are only defined
  when both point into the same object. Your direction test must not rely
  on comparing unrelated pointers that way. See pointers(7).
