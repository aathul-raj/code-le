---
title: morton_encode
summary: interleave coordinates into Z-order codes, and add them without decoding
kind: fn
topics: [bits, encoding]
difficulty: 3
minutes: 20
refs: [bitwise-ops, stdint.h]
---

## SYNOPSIS

```c
#include <stdint.h>

uint32_t morton_encode(uint16_t x, uint16_t y);
void morton_decode(uint32_t z, uint16_t *x, uint16_t *y);
uint32_t morton_add(uint32_t a, uint32_t b);
```

## DESCRIPTION

A **Morton code** (Z-order code) packs a 2-D point into one integer by
interleaving the bits of its coordinates. Sorting points by Morton code keeps
nearby points close in memory, which is why quadtrees, texture swizzling and
spatial databases use it.

Bit *i* of *x* goes to bit `2i` of the code (the **even** bits), and bit *i*
of *y* goes to bit `2i + 1` (the **odd** bits):

```
x = 5 = 101,  y = 3 = 011
code bits (high to low):  y2 x2 y1 x1 y0 x0  =  0 1 1 0 1 1  =  0x1b
```

**morton_encode()** returns the code of the point (*x*, *y*).

**morton_decode()** is its inverse: it stores the coordinates of *z* in
*\*x* and *\*y*. Every 32-bit value is a valid code.

**morton_add()** returns the code of the point whose coordinates are the
sums of the coordinates of *a* and *b*. **Each coordinate wraps modulo
2^16 independently**: a carry out of the top of *x* is discarded and never
disturbs *y*, and vice versa.

```
morton_add(code(0xffff, 5), code(1, 0)) == code(0, 5)
```

## RETURN VALUE

**morton_encode()** and **morton_add()** return a code.

## EXAMPLES

```
morton_encode(3, 0)            -> 0x00000005
morton_encode(0, 1)            -> 0x00000002
morton_encode(5, 3)            -> 0x0000001b
morton_encode(0xffff, 0)       -> 0x55555555
morton_encode(0x1234, 0x5678)  -> 0x232c2f90
morton_decode(0xaaaaaaaa)      -> x = 0, y = 0xffff
morton_add(0x5, 0x5)           -> 0x00000014   (3,0) + (3,0) = (6,0)
morton_add(0x55555577, 0x1)    -> 0x00000022   (0xffff,5) + (1,0) = (0,5)
```

Note that plain `a + b` is not the answer: in `0x5 + 0x5`, the carry out of
bit 0 lands in bit 1, which belongs to *y*.

## CONSTRAINTS

- No loops are needed; aim for a fixed sequence of shift-and-mask steps
  ("magic numbers"). A loop over the 16 bit positions also passes.
- **morton_add()** can be done without decoding, in a few operations. Decoding,
  adding and re-encoding also passes.
