---
title: stdint.h(0p)
summary: fixed-width integer types and their limits
---

## SYNOPSIS

```c
#include <stdint.h>
```

## TYPES

```
int8_t   int16_t   int32_t   int64_t     exact width, two's complement
uint8_t  uint16_t  uint32_t  uint64_t    exact width, unsigned
intptr_t uintptr_t                       can hold a pointer
intmax_t uintmax_t                       widest integer type
size_t   (from stddef.h)                 result of sizeof, unsigned
```

## LIMITS

```
INT8_MIN   -128                   INT8_MAX   127          UINT8_MAX  255
INT16_MIN  -32768                 INT16_MAX  32767        UINT16_MAX 65535
INT32_MIN  -2147483648            INT32_MAX  2147483647   UINT32_MAX 4294967295
INT64_MIN  -9223372036854775808   INT64_MAX  9223372036854775807
UINT64_MAX 18446744073709551615
SIZE_MAX   largest size_t
```

## CONSTANT MACROS

`INT64_C(x)` and `UINT64_C(x)` give a literal of the right type, for example
`UINT64_C(1) << 40`. Writing `1 << 40` is undefined, because `1` is an `int`.

## NOTES

**code-le compiles to 32-bit WebAssembly.** `int` and `long` are both 32 bits
there, and pointers are 4 bytes. Use the fixed-width types whenever the width
matters.

Printing: `<inttypes.h>` provides `PRId64`, `PRIu64` and `PRIx64`. Casting to
`long long` and using `%lld` / `%llu` also works.

## SEE ALSO

twos-complement(7), limits.h(0p)
