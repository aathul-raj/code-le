### Scientific notation in binary

A `float` stores a number the way scientific notation does, but in base 2:
`-6.5` is `-1.625 × 2^2`, and in binary `-1.101 × 2^2`. IEEE 754 **binary32**
packs three fields into 32 bits:

```
 31 | 30 ......... 23 | 22 ........................ 0
  s |    E (8 bits)   |         F (23 bits)
sign  biased exponent        fraction
```

- **sign**: 1 means negative.
- **E**: the exponent plus a **bias** of 127, so that it's stored as an
  unsigned field. E = 129 means 2^2.
- **F**: the bits after the binary point. For normal numbers the leading
  `1.` is **implicit**, not stored, which buys one free bit of precision. So
  the full significand is 24 bits: `1.F`.

```
value = (-1)^s × 1.F × 2^(E - 127)        for 1 <= E <= 254
```

The two extreme exponent values are reserved:

- **E = 255**: infinity if F = 0, otherwise NaN ("not a number", the result
  of `0.0 / 0.0`). A NaN compares unequal even to itself, so `x != x` is the
  classic NaN test.
- **E = 0**: zero if F = 0 (and there are two zeros, +0 and -0, which
  compare equal), otherwise a **subnormal**: `0.F × 2^-126`, with **no**
  implicit 1. Subnormals fill the gap between the smallest normal number,
  2^-126, and zero, trading precision for range ("gradual underflow").

`binary64` (`double`) is the same design with 1 + 11 + 52 bits and a bias of
1023.

### Why 0.1 + 0.2 != 0.3

Only fractions whose denominator is a power of two are exact in binary.
0.1 is 1/10, a repeating binary fraction, so it's stored rounded:
`0.1f` is exactly 0.100000001490116119384765625. Every operation rounds
its result to the nearest representable value. So compare floats with a
tolerance suited to the problem, never use them for money, and remember that
integers above 2^24 (for `float`) or 2^53 (for `double`) can't all be
represented.

### Looking at the bits: the aliasing rule

To inspect a float's fields you need its bits as an integer. The obvious
way is wrong:

```c
uint32_t bits = *(uint32_t *)&x;      /* undefined behaviour */
```

C's **strict aliasing** rule says an object may only be accessed through an
lvalue of its own type (or a compatible type, or a character type). The
optimiser relies on this: it assumes a `uint32_t *` and a `float *` never
point at the same memory, so it may reorder or delete the accesses, and
code like this really does break at `-O2`. The correct way is to **copy the
bytes**:

```c
uint32_t bits;
memcpy(&bits, &x, sizeof bits);       /* defined; compiles to one register move */
```

(C also allows reading a union member other than the one last written, and
that's the other legal idiom. C++ doesn't allow it. `memcpy` works in both.)

### Worked example: decoding a half-precision float

**binary16** (used in graphics and machine learning) has 1 sign bit, 5
exponent bits (bias 15) and 10 fraction bits. Same rules, smaller fields:

```c
#include <math.h>      /* ldexp(m, e) = m × 2^e */

double half_to_double(uint16_t h)
{
    unsigned s = h >> 15, e = (h >> 10) & 0x1F, f = h & 0x3FF;
    double v;
    if (e == 31)
        v = f ? NAN : INFINITY;
    else if (e == 0)
        v = ldexp(f, -24);                  /* subnormal: 0.f × 2^-14 = f × 2^-24 */
    else
        v = ldexp(f | 0x400, (int)e - 25);  /* 1.f × 2^(e-15) = (f | 2^10) × 2^(e-15-10) */
    return s ? -v : v;
}
```

Notice the trick in the last two lines: treat the significand as an
**integer** (here 11 bits with the implicit 1 restored as bit 10) and fold
the binary point into the exponent. Subnormals have no bit 10, so if you want
them in the same `1.fff` form as normals, shift the fraction left until its
top bit reaches that position, and lower the exponent by one for each shift.
