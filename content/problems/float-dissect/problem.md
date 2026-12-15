---
title: float_dissect
summary: take an IEEE 754 float apart into its fields and classify it
kind: fn
introduces: [floating-point, aliasing]
reviews: [bitwise, structs, bytes, tagged-unions]
rating: 2250
minutes: 20
refs: [ieee754, bitwise-ops, stdint.h]
reading:
  - { title: "Fabien Sanglard: Floating point visually explained", url: "https://fabiensanglard.net/floating_point_visually_explained/" }
  - { title: "What Every Computer Scientist Should Know About Floating-Point Arithmetic", url: "https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html" }
takeaway: "A float is a sign, a biased exponent and a fraction with an implicit leading 1 (except for subnormals); to look at an object's bits through another type, copy them with memcpy, because pointer casts break the aliasing rules."
---

## SYNOPSIS

```c
#include "problem.h"   /* already included for you */

enum fclass { FC_ZERO, FC_SUBNORMAL, FC_NORMAL, FC_INF, FC_NAN };

struct fparts {
    unsigned sign;        /* sign bit: 0 or 1 */
    unsigned biased;      /* raw 8-bit exponent field, 0..255 */
    uint32_t fraction;    /* raw 23-bit fraction field */
    enum fclass cls;      /* what kind of value this is */
    int exp;              /* unbiased exponent */
    uint32_t significand; /* normalised 24-bit significand */
};

void float_dissect(float x, struct fparts *out);
```

## DESCRIPTION

**float_dissect()** examines the bit pattern of the IEEE 754 binary32 value
*x* and fills in every field of *\*out*.

A binary32 is 32 bits: bit 31 is the sign, bits 30-23 are the biased
exponent field *E*, bits 22-0 are the fraction field *F*. Store those three
raw fields in *sign*, *biased* and *fraction*.

Set *cls* from the fields:

| E | F | cls |
|---|---|-----|
| 0 | 0 | `FC_ZERO` |
| 0 | nonzero | `FC_SUBNORMAL` |
| 1-254 | any | `FC_NORMAL` |
| 255 | 0 | `FC_INF` |
| 255 | nonzero | `FC_NAN` |

For every **finite, nonzero** *x*, set *exp* and *significand* so that

```
|x| = significand * 2^(exp - 23)     with  2^23 <= significand < 2^24
```

That is, *significand* always has bit 23 set (it is the binary `1.fff...`
with the point removed), and *exp* is exactly `floor(log2(|x|))`.

- For a normal number that is simply `exp = E - 127` and
  `significand = F | (1 << 23)`.
- For a **subnormal** the value is `F * 2^-149` with no implicit leading 1.
  You must shift *F* left until its highest set bit reaches bit 23 and lower
  *exp* by the same amount. So the smallest subnormal, `F = 1`, has
  `exp = -149`, and *exp* for subnormals ranges from -149 to -127.

For zeros, infinities and NaNs, set both *exp* and *significand* to 0.

The sign is reported for every class, including `-0.0` and NaNs with the sign
bit set.

## EXAMPLES

```
 1.0f       sign 0  biased 127  fraction 0x000000  FC_NORMAL     exp   0  sig 0x800000
-6.5f       sign 1  biased 129  fraction 0x500000  FC_NORMAL     exp   2  sig 0xd00000
 0.1f       sign 0  biased 123  fraction 0x4ccccd  FC_NORMAL     exp  -4  sig 0xcccccd
-0.0f       sign 1  biased   0  fraction 0x000000  FC_ZERO       exp   0  sig 0
 2^-149     sign 0  biased   0  fraction 0x000001  FC_SUBNORMAL  exp -149 sig 0x800000
 2^-140     sign 0  biased   0  fraction 0x000200  FC_SUBNORMAL  exp -140 sig 0x800000
 inf        sign 0  biased 255  fraction 0x000000  FC_INF        exp   0  sig 0
```

## CONSTRAINTS

- Read the bits with `memcpy` into a `uint32_t`. Casting a `float *` to a
  `uint32_t *` and dereferencing it breaks C's aliasing rules.
- No `<math.h>`, and no floating-point arithmetic is needed at all.
