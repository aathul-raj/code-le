---
title: bitwise-ops(7)
summary: C bit manipulation operators, their pitfalls, and standard idioms
---

## OPERATORS

```
a & b     AND: 1 where both are 1          select bits (masking)
a | b     OR:  1 where either is 1         set bits
a ^ b     XOR: 1 where they differ         toggle bits; x ^ x == 0
~a        NOT: flip every bit
a << n    shift left, zeros enter at the bottom
a >> n    shift right
```

Precedence trap: `&`, `^` and `|` bind **looser** than `==` and `!=`.
`x & 1 == 0` parses as `x & (1 == 0)`. Always parenthesise: `(x & 1) == 0`.

## PROMOTIONS

Operands narrower than `int` (`uint8_t`, `uint16_t`, `char`) are promoted to
`int` before any operator applies. So `(uint8_t)0x80 << 24` is computed as a
signed `int` and overflows into the sign bit, which is undefined. `~(uint8_t)0`
is the `int` `-1`, not `0xff`. Convert to the width you want first:
`(uint32_t)b << 24`.

## SHIFT RULES

- Shifting by a negative count, or by **>= the width** of the promoted left
  operand, is undefined. `x << 32` on a 32-bit value is not 0; it is UB, and
  real CPUs disagree (x86 masks the count to 5 bits, giving `x`).
- Left-shifting a signed value is undefined if the result does not fit,
  including shifting a 1 into the sign bit: `1 << 31` is UB, `1u << 31` is fine.
- Right-shifting a **negative** signed value is implementation-defined. Most
  compilers do an arithmetic shift (copying the sign bit), but portable code
  shifts unsigned values, where zeros always enter from the top.
- `1 << 40` is UB because `1` is an `int`. Use `UINT64_C(1) << 40`.

## IDIOMS

```c
x & (1u << i)                 /* test bit i (nonzero if set) */
x | (1u << i)                 /* set bit i */
x & ~(1u << i)                /* clear bit i */
x ^ (1u << i)                 /* toggle bit i */
(x >> i) & 1u                 /* bit i as 0 or 1 */
(1u << k) - 1                 /* mask of the low k bits, 0 <= k < 32 */
x & (x - 1)                   /* clear the lowest set bit */
x & (0u - x)                  /* isolate the lowest set bit */
x | (x - 1)                   /* set every bit below the lowest set bit */
(x & (x - 1)) == 0            /* x is zero or a power of two */
(x & m) | (y & ~m)            /* take bits from x where m is 1, else from y */
(x << r) | (x >> (32 - r))    /* rotate left, 0 < r < 32 only */
```

## MASK CONSTANTS

```
0x55555555   0101 0101 ...   even bits (0, 2, 4, ...)
0xaaaaaaaa   1010 1010 ...   odd bits
0x33333333   0011 0011 ...   low 2 bits of each nibble
0x0f0f0f0f   0000 1111 ...   low nibble of each byte
0x00ff00ff                   low byte of each 16-bit half
0x0000ffff                   low 16 bits
```

Masks like these let one operation act on many independent lanes of a word
at once ("SWAR", SIMD within a register).

## SMEARING

Repeatedly OR-ing a value with right shifts of itself copies its highest set
bit into every lower position:

```c
x |= x >> 1; x |= x >> 2; x |= x >> 4; x |= x >> 8; x |= x >> 16;
/* 0x00480000 -> 0x007fffff */
```

## HEX AND BINARY

Each hex digit is exactly four bits: `0`=`0000`, `5`=`0101`, `a`=`1010`,
`f`=`1111`. Bit *i* of a word has value 2^*i*; bit 0 is the least significant.

## SEE ALSO

twos-complement(7), stdint.h(0p)
