---
title: twos-complement(7)
summary: how signed integers are stored, and where they overflow
---

## DESCRIPTION

An N-bit two's complement integer stores values from **-2^(N-1)** to
**2^(N-1) - 1**. For `int64_t` that range is `-9223372036854775808` ..
`9223372036854775807`. For `int32_t` it's `-2147483648` .. `2147483647`.

The bit pattern of `-x` is `~x + 1`: invert all bits and add one.

```
  5 = 0000 0101
 ~5 = 1111 1010
 -5 = 1111 1011
```

The top bit is the sign bit. The most negative value (`1000...0`) has **no
positive counterpart**. Negating it gives back the same bit pattern.

## OVERFLOW RULES IN C

- **Signed overflow is undefined behaviour.** `INT_MAX + 1`, `-INT_MIN` and
  `INT_MIN / -1` let the compiler assume they never happen, and optimisers do
  exploit that.
- **Unsigned arithmetic wraps** modulo 2^N, and that is well defined.
- Converting a negative signed value to unsigned adds 2^N, which is also well
  defined. `(uint32_t)-1 == 0xffffffff`.
- Converting an out-of-range value *to* a signed type is implementation-defined.

## IDIOMS

```c
/* magnitude of any int64_t, without UB */
uint64_t mag = v < 0 ? (uint64_t)0 - (uint64_t)v : (uint64_t)v;

/* overflow-checked add */
if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) /* overflow */;

/* arithmetic vs logical right shift: >> on a negative signed value is
   implementation-defined; shift unsigned values when you want zeros shifted in */
```

## SEE ALSO

stdint.h(0p), limits.h(0p)
