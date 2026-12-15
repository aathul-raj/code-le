---
title: strtoi64
summary: parse a 64-bit integer the way strtol does, endptr and all
kind: fn
introduces: [robust-parsing]
reviews: [undefined-behavior, twos-complement, ptr-to-ptr, chars]
rating: 2000
minutes: 25
refs: [strtol, twos-complement, stdint.h, ascii]
reading:
  - { title: "man 3 strtol", url: "https://man7.org/linux/man-pages/man3/strtol.3.html" }
takeaway: "A robust parser defines exactly what it accepts, reports where it stopped, tells 'no input' apart from a legitimate zero, and detects overflow before doing the arithmetic that would overflow."
---

## SYNOPSIS

```c
#include <stdint.h>

int64_t strtoi64(const char *s, char **endptr, int base, int *overflow);
```

## DESCRIPTION

**strtoi64()** converts the initial part of the string *s* to an `int64_t`,
following the rules of **strtoll**(3):

1. Skip leading white space: `' '`, `\t`, `\n`, `\v`, `\f`, `\r`.
2. Accept an optional `+` or `-`.
3. Determine the base:
   - *base* 2..36: use it. If *base* is 16, an optional `0x` or `0X`
     prefix is skipped.
   - *base* 0: `0x`/`0X` prefix means 16, otherwise a leading `0` means
     8, otherwise 10.
4. Read the **longest** run of digits valid in that base. Digits are `0`-`9`
   then letters `a`-`z` or `A`-`Z` for 10-35. A digit whose value is
   `>= base` ends the run.

*endptr*, if not NULL, receives a pointer to the first character after the
digits that were used.

Two subtle rules about *endptr*:

- If **no digits** were found (empty string, only white space, a sign with
  nothing after it, `"xyz"`), the result is 0 and `*endptr = s`, the
  **original** pointer, not the position after the white space or sign.
- A `0x` prefix counts only if a hex digit follows it. For `"0x"` or
  `"0xg"` with base 0 or 16, the `0` is parsed as the number 0 and
  `*endptr` points at the `x`.

If the value is outside the range of `int64_t`, the result is clamped:
`INT64_MAX` for a positive value, `INT64_MIN` for a negative one. All the
digits are still consumed, so *endptr* lands after the whole digit run.

If *base* is not 0 and not in 2..36, return 0, set `*endptr = s` and do
nothing else.

## RETURN VALUE

The converted value, clamped on overflow. If *overflow* is not NULL,
`*overflow` is set to 1 when the value was clamped and to 0 otherwise
(including the no-digits and bad-base cases).

## EXAMPLES

```
s                      base  result              endptr at   overflow
"  -42abc"             10    -42                 "abc"       0
"0x1F"                 0     31                  ""          0
"0755"                 0     493                 ""          0
"z"                    36    35                  ""          0
"0x"                   0     0                   "x"         0
"  +"                  10    0                   s (start)   0
"99999999999999999999" 10    INT64_MAX           ""          1
```

## CONSTRAINTS

- No `strtol` family or `sscanf`. Every `int64_t` must parse exactly,
  including `-9223372036854775808`.
- No 128-bit arithmetic.
