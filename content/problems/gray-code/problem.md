---
title: gray_code
summary: convert between binary and reflected Gray code, and step through the sequence
kind: fn
topics: [bits, encoding]
difficulty: 1
minutes: 10
refs: [bitwise-ops, stdint.h]
---

## SYNOPSIS

```c
#include <stdint.h>

uint32_t to_gray(uint32_t n);
uint32_t from_gray(uint32_t g);
uint32_t gray_next(uint32_t g);
```

## DESCRIPTION

The **reflected binary Gray code** orders all 2^32 words so that consecutive
words differ in exactly one bit. Position *n* of the sequence holds the code
`n ^ (n >> 1)`:

```
n     0    1    2    3    4    5    6    7
gray  000  001  011  010  110  111  101  100
```

**to_gray()** returns the Gray code at position *n*.

**from_gray()** is its inverse: it returns the position *n* whose code is *g*,
so `from_gray(to_gray(n)) == n` for every *n*. Bit *i* of *n* is the XOR of
bits *i* through 31 of *g*.

**gray_next()** returns the code that follows *g* in the sequence. The
sequence is cyclic: the last code, at position `2^32 - 1`, is `0x80000000`,
and its successor is the first code, 0. (It too differs from `0x80000000` in a
single bit.)

## RETURN VALUE

Each function returns a `uint32_t` as described. All inputs are valid.

## EXAMPLES

```
to_gray(5)             -> 7         101 -> 111
to_gray(0xffffffff)    -> 0x80000000
from_gray(7)           -> 5
from_gray(0x80000000)  -> 0xffffffff
gray_next(2)           -> 6         010 -> 110
gray_next(0x80000000)  -> 0
```

## CONSTRAINTS

- No loops over all 2^32 values, obviously; each call should be a handful of
  operations. A loop over the 32 bit positions is fine.
