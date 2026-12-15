---
title: layout
summary: "compute what the compiler does: member offsets, padding and sizeof for any struct"
kind: fn
introduces: [layout]
reviews: [structs, bytes, strings, int-division]
rating: 1800
minutes: 25
refs: []
reading:
  - { title: "Wikipedia: data structure alignment", url: "https://en.wikipedia.org/wiki/Data_structure_alignment" }
takeaway: "Each member sits at the next offset that is a multiple of its alignment, and sizeof rounds up to the struct's largest alignment so arrays stay aligned; ordering members from largest alignment to smallest removes all internal padding."
---

## SYNOPSIS

```c
#include <stddef.h>

size_t layout(const char *fields, size_t *offsets, size_t *align);
size_t min_size(const char *fields);
```

## DESCRIPTION

*fields* describes a struct's members in declaration order, one letter per
member, using this table (a typical 64-bit machine):

```
code   type          size   alignment
c      char           1      1
s      short          2      2
i      int            4      4
f      float          4      4
l      long long      8      8
d      double         8      8
p      any pointer    8      8
```

A letter may be followed by a decimal count *n* (1 to 1000), which makes
the member an **array** of *n* elements of that type: `c3` is `char[3]`
and `i10` is `int[10]`. *fields* is always valid and has at least one
member, so `"cd"` is `struct { char a; double b; }` and `"c3ip"` is
`struct { char a[3]; int b; void *c; }`.

**layout()** lays the members out exactly as a C compiler does, stores
the byte offset of member *k* in `offsets[k]` (the array has room for every
member), stores the struct's alignment in *\*align*, and returns
`sizeof` of the struct.

**min_size()** returns the smallest `sizeof` the same members could have if
they were declared in the best possible order.

## RETURN VALUE

The struct's size, as described.

## EXAMPLES

```
layout("cic", off, &a)   -> 12    off = {0, 4, 8}    a = 4
layout("dcs", off, &a)   -> 16    off = {0, 8, 10}   a = 8
layout("c3i", off, &a)   -> 8     off = {0, 4}       a = 4
layout("c", off, &a)     -> 1     off = {0}          a = 1

min_size("cic")          -> 8      as "icc"
min_size("pcpc")         -> 24     as "ppcc"
```
