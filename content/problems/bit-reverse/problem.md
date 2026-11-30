---
title: reverse_bits
summary: mirror the bits of a 32-bit word and count its trailing zeros
kind: fn
topics: [bits, integers]
difficulty: 1
minutes: 10
refs: [bitwise-ops, stdint.h]
---

## SYNOPSIS

```c
#include <stdint.h>

uint32_t reverse_bits(uint32_t x);
int ctz32(uint32_t x);
```

## DESCRIPTION

**reverse_bits()** returns *x* with its 32 bits in the opposite order: bit 0
of the result is bit 31 of *x*, bit 1 is bit 30, and so on, so bit *i* moves to
bit `31 - i`.

**ctz32()** returns the number of trailing zero bits in *x*, that is, the index
of its lowest set bit. If *x* is zero, every one of its 32 bits is a trailing
zero, so **ctz32(0)** returns **32**.

## RETURN VALUE

**reverse_bits()** returns the reversed word. **ctz32()** returns a value in
`[0, 32]`.

## EXAMPLES

```
reverse_bits(0x00000001)  -> 0x80000000
reverse_bits(0x0000000f)  -> 0xf0000000
reverse_bits(0x12345678)  -> 0x1e6a2c48
ctz32(0x00000008)         -> 3
ctz32(0x80000000)         -> 31
ctz32(0)                  -> 32
```

## CONSTRAINTS

- No compiler builtins (`__builtin_ctz`, `__builtin_bitreverse32`, ...).
- A loop over all 32 bits is accepted, but try the branch-free version: five
  swap steps for **reverse_bits()**, five halving steps for **ctz32()**.
