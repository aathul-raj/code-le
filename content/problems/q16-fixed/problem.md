---
title: q16_mul
summary: multiply and divide Q16.16 fixed-point numbers with rounding and saturation
kind: fn
reviews: [undefined-behavior, twos-complement]
rating: 1700
minutes: 20
refs: [twos-complement, stdint.h]
---

## SYNOPSIS

```c
#include <stdint.h>

typedef int32_t q16_t;

q16_t q16_mul(q16_t a, q16_t b);
q16_t q16_div(q16_t a, q16_t b);
```

## DESCRIPTION

A **Q16.16** number is an `int32_t` whose real value is the integer divided by
2^16 = 65536. The high 16 bits hold the signed integer part, the low 16 bits
the fraction. `0x00010000` is 1.0, `0x00018000` is 1.5, `0xffff0000` is -1.0,
and the step between neighbours (1 ulp) is 1/65536.

**q16_mul()** returns *a* × *b*. **q16_div()** returns *a* ÷ *b*. Both compute
the result as if with infinite precision, then:

1. **Round to the nearest** Q16.16 value. A result exactly halfway between two
   neighbours rounds **away from zero**: +0.5 ulp becomes +1 ulp, and
   -0.5 ulp becomes -1 ulp. Rounding is symmetric: `f(-x) == -f(x)`.
2. **Saturate**: if the rounded result is above `INT32_MAX` (about
   32767.99998), return `INT32_MAX`; if below `INT32_MIN` (-32768.0 exactly),
   return `INT32_MIN`. `INT32_MIN` itself is representable and is not an
   overflow.

Division by zero returns `INT32_MAX` if *a* > 0, `INT32_MIN` if *a* < 0, and
0 if *a* is 0.

## RETURN VALUE

The rounded, saturated Q16.16 result.

## EXAMPLES

```
q16_mul(0x00018000, 0x00020000)  -> 0x00030000   1.5 * 2.0 = 3.0
q16_mul(0xfffe8000, 0x00020000)  -> 0xfffd0000   -1.5 * 2.0 = -3.0
q16_mul(0x00000001, 0x00008000)  -> 0x00000001   1 ulp * 0.5: tie, away from 0
q16_mul(0xffffffff, 0x00008000)  -> 0xffffffff   -1 ulp * 0.5: tie, away from 0
q16_mul(0x00c80000, 0x00c80000)  -> 0x7fffffff   200 * 200 saturates
q16_div(0x00010000, 0x00030000)  -> 0x00005555   1/3 = 21845.33 ulp
q16_div(0x00020000, 0x00030000)  -> 0x0000aaab   2/3 = 43690.67 ulp
q16_div(0x80000000, 0xffff0000)  -> 0x7fffffff   -32768 / -1 saturates
```

## CONSTRAINTS

- 64-bit integer intermediates (`int64_t`, `uint64_t`) are allowed and
  recommended. No floating point.
- No undefined behaviour: no signed overflow, no left shift of a negative
  value.

## NOTES

`>>` on a negative signed value is implementation-defined in C; on common
compilers it is an arithmetic shift, which rounds towards minus infinity, not
towards zero.
