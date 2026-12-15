### Integer types have sizes, and the sizes vary

| type | at least | here (wasm32) | x86-64 Linux | 64-bit Windows |
|------|---------:|--------------:|-------------:|---------------:|
| `char` | 8 bits | 8 | 8 | 8 |
| `short` | 16 | 16 | 16 | 16 |
| `int` | 16 | 32 | 32 | 32 |
| `long` | 32 | **32** | **64** | **32** |
| `long long` | 64 | 64 | 64 | 64 |
| pointers, `size_t` | | 32 | 64 | 64 |

Code that assumes `long` holds a pointer, or that `int` holds any file size,
breaks when it moves to another machine. When the width matters, say so with
**`<stdint.h>`**: `int8_t`, `int16_t`, `int32_t` and `int64_t` are exactly
that many bits, `uint8_t` to `uint64_t` are their unsigned twins, and
`INT32_MAX`, `UINT64_MAX` and friends are their limits. Use `size_t` for
sizes and indices, and plain `int` when "about ±2 billion" is plenty.

**Unsigned** types can't be negative. Their arithmetic wraps around modulo
2^N: `(uint32_t)0 - 1` is 4294967295. That's well defined, and occasionally
exactly what you want.

### Rule 1: the operands decide the type

This is the rule behind most integer bugs in C:

> An operation is carried out in a type chosen from **its operands only**.
> Where the result goes afterwards plays no part.

```c
uint64_t big = 70000 * 70000;           /* WRONG: int * int is done in int,
                                           it overflows, and then the broken
                                           result is widened */
uint64_t big = (uint64_t)70000 * 70000; /* right: one operand is 64-bit, so
                                           the multiplication is too */
```

Converting one operand **before** the operation fixes it. Converting the
result afterwards is too late.

### Rule 2: small types are promoted to int

Before any arithmetic, operands narrower than `int` (`char`, `short`,
`uint8_t`, `uint16_t`, `bool`) are converted to `int`. This is the **integer
promotion**. So two `uint8_t` values never wrap when you add them, because
the addition happens in `int`. And `uint16_t * uint16_t` is computed in
**signed** `int`, which can overflow.

### Rule 3: mixing signed and unsigned converts to unsigned

When the two operands still differ after promotion, the **usual arithmetic
conversions** pick a common type. The rule that bites is this one: if one
operand is unsigned and at least as wide as `int`, the **signed operand is
converted to unsigned**. A negative number converted to unsigned becomes
huge: -1 becomes 4294967295.

```c
int a = -1;
unsigned b = 0;
if (a < b)         /* false! a becomes 4294967295 before comparing */
```

Comparisons follow the same rule, so `-1 < 0u` is false. Compilers warn about
it with `-Wsign-compare`. To compare correctly, handle the negative case
first (a negative number is less than every unsigned one), or convert both
to a type that holds every value of both, such as `int64_t`.

### Rule 4: size_t loops can't count below zero

`for (size_t i = n - 1; i >= 0; i--)` never ends, because `i >= 0` is always
true for an unsigned `i`. Worse, if `n` is 0, then `n - 1` is the largest
`size_t` and the first read is far outside the array. Make the test happen
before the step that could wrap:

```c
for (size_t i = n; i > 0; i--)    /* use v[i - 1] in the body */
```

### Worked example: bytes in a number of megabytes

```c
uint64_t mb_to_bytes(uint32_t mb)
{
    return (uint64_t)mb * 1024 * 1024;   /* the cast is on mb, before any * */
}
```

Evaluation goes left to right, so `(uint64_t)mb * 1024` is a 64-bit
multiplication, and so is the next one. `(uint64_t)(mb * 1024 * 1024)` would
do both in 32 bits and wrap for anything over 4095 MB.

The same reasoning tells you when **not** to widen: an average of two 32-bit
values can be computed in 64 bits, where the sum can't wrap, or rearranged so
that no intermediate value ever exceeds the inputs.
