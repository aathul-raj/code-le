---
title: ieee754(7)
summary: IEEE 754 binary32 and binary64 floating-point formats
---

## DESCRIPTION

C's `float` and `double` are, on every platform code-le targets, the IEEE 754
**binary32** and **binary64** formats. A value is stored as three fields:
a sign bit *s*, a biased exponent *E* and a fraction *F*.

```
binary32 (float):   s:1 | E:8  | F:23     bias 127
binary64 (double):  s:1 | E:11 | F:52     bias 1023
```

The sign is the most significant bit, then the exponent, then the fraction.

## INTERPRETATION (binary32)

```
E = 0,       F = 0      +-0.0                       (signed zero)
E = 0,       F != 0     (-1)^s * 0.F * 2^-126       subnormal
1 <= E <= 254           (-1)^s * 1.F * 2^(E - 127)  normal
E = 255,     F = 0      +-infinity
E = 255,     F != 0     NaN (not a number)
```

`1.F` means the binary number with a 1 before the point and the 23 fraction
bits after it. The leading 1 of a normal number is **implicit**: it isn't
stored, which buys one extra bit of precision. Subnormals have no implicit 1;
they extend the range down towards zero in evenly spaced steps of `2^-149`.

For binary64 replace 126/127/254/255/149 with 1022/1023/2046/2047/1074.

## KEY VALUES (binary32)

```
0x00000000   +0.0              0x80000000   -0.0
0x00000001   2^-149            smallest subnormal, about 1.4e-45
0x007fffff   largest subnormal (just below 2^-126)
0x00800000   2^-126            FLT_MIN, smallest normal, about 1.18e-38
0x3f800000   1.0
0x40000000   2.0
0xbf800000   -1.0
0x3dcccccd   0.1f (rounded; 0.1 is not exactly representable)
0x4b800000   2^24              above this not every integer is representable
0x7f7fffff   FLT_MAX, about 3.40e38
0x7f800000   +infinity         0xff800000   -infinity
0x7fc00000   a quiet NaN
```

## PRECISION

A binary32 has 24 significant bits (23 stored + 1 implicit), roughly 7
decimal digits. A binary64 has 53, roughly 15-16 digits. Integers are exact
up to 2^24 in a float and 2^53 in a double; beyond that only some are
representable, and converting a large integer rounds to the nearest one that
is. So `(double)n` for a 64-bit `n` can be off by up to 1024.

## ROUNDING

Arithmetic results are rounded to the nearest representable value, with ties
going to the one whose last bit is 0 ("round half to even"). `sqrt` is
correctly rounded too. Correct rounding of the *double* result does not mean
the result is correct for the original integer question.

## COMPARISONS

- `+0.0 == -0.0` is true, though the bits differ.
- A NaN compares unequal to everything, including itself: `x != x` is true
  exactly when `x` is NaN.
- Ordering of bit patterns: for non-negative floats, larger bit patterns (as
  unsigned integers) mean larger values.

## READING THE BITS IN C

```c
uint32_t bits;
memcpy(&bits, &f, sizeof bits);   /* defined */
```

Dereferencing a cast pointer, `*(uint32_t *)&f`, breaks the strict aliasing
rule and is undefined. A union works in C (not in C++). `memcpy` is clearest,
and compilers compile it to a plain register move.

## SEE ALSO

bitwise-ops(7), stdint.h(0p)
