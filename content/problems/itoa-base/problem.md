---
title: itoa_base
summary: format a 64-bit integer in any base from 2 to 36
kind: fn
introduces: [twos-complement]
reviews: [int-types, conversions, chars, strings]
rating: 1400
minutes: 15
refs: [twos-complement, ascii, stdint.h]
reading:
  - { title: "Wikipedia: two's complement", url: "https://en.wikipedia.org/wiki/Two%27s_complement" }
takeaway: "Signed integers have one more negative value than positive ones, so -INT_MIN doesn't exist: take magnitudes in the unsigned type of the same width, where 0u - x is always defined."
---

## SYNOPSIS

```c
#include <stddef.h>
#include <stdint.h>

char *itoa_base(int64_t value, int base, char *buf, size_t cap);
```

## DESCRIPTION

**itoa_base()** writes the textual representation of *value* in radix *base*
into *buf* as a NUL-terminated string, and returns *buf*.

Digits are `0`-`9` followed by lowercase `a`-`z`, so base 36 uses every digit
and letter. Negative values get a leading `-`. Zero is `"0"`. There are no
leading zeros and no prefix such as `0x`.

*cap* is the total size of *buf* in bytes, including room for the terminating
NUL. You must never write past `buf[cap - 1]`.

## RETURN VALUE

Returns *buf* on success. Returns **NULL** if *base* is outside `[2, 36]`, or if
the result plus its NUL terminator does not fit in *cap* bytes. On failure the
contents of *buf* are unspecified, but you still must not overflow it.

## EXAMPLES

```
itoa_base(255, 16, buf, 16)   -> "ff"
itoa_base(-10, 2, buf, 16)    -> "-1010"
itoa_base(1295, 36, buf, 16)  -> "zz"
itoa_base(255, 16, buf, 2)    -> NULL   (needs 3 bytes)
itoa_base(7, 1, buf, 16)      -> NULL   (bad base)
```

## CONSTRAINTS

- Every `int64_t` must work. Yes, every one.
- No `printf` family functions, and no allocation.

## NOTES

Think about what `-value` means for the most negative 64-bit integer.
