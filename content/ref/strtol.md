---
title: strtol(3)
summary: convert a string to a long integer, and how endptr and overflow work
---

## SYNOPSIS

```c
#include <stdlib.h>

long               strtol (const char *s, char **endptr, int base);
long long          strtoll(const char *s, char **endptr, int base);
unsigned long      strtoul(const char *s, char **endptr, int base);
unsigned long long strtoull(const char *s, char **endptr, int base);
int                atoi(const char *s);     /* no error reporting at all */
```

## DESCRIPTION

**strtol()** converts the initial part of *s* to a `long`:

1. Leading white space is skipped (as by **isspace**(3): in the C locale
   that is space, `\t`, `\n`, `\v`, `\f`, `\r`).
2. An optional `+` or `-` sign.
3. If *base* is 0 or 16, an optional `0x` or `0X` prefix. If *base* is 0,
   the base is then 16 after `0x`, 8 if the number starts with `0`, and 10
   otherwise. Otherwise *base* must be 2..36.
4. The longest run of digits valid in *base*: `0`-`9`, then `a`-`z` or
   `A`-`Z` standing for 10-35.

Parsing stops at the first character that does not fit. If *endptr* is not
NULL, `*endptr` is set to that character. If no digits were found at all,
the function returns 0 and sets `*endptr` to *s* itself (not to the
position after skipped white space or sign).

The `0x` prefix is only consumed when a hex digit follows it: `"0xz"`
parses as `0`, with `*endptr` pointing at the `x`.

## RETURN VALUE

The converted value. On overflow, **strtol()** returns `LONG_MAX` or
`LONG_MIN` (by sign) and sets `errno` to `ERANGE`; all the digits are still
consumed. With an invalid *base*, it returns 0 and may set `errno` to
`EINVAL`.

The `strtoul` variants accept a `-` sign and negate the result in
unsigned arithmetic: `strtoul("-1", 0, 10)` is `ULONG_MAX`.

## USAGE

Because 0 is a valid result, the only reliable error check uses both
*endptr* and `errno`:

```c
errno = 0;
char *end;
long v = strtol(s, &end, 10);
if (end == s)            /* no digits */
if (*end != '\0')        /* trailing junk */
if (errno == ERANGE)     /* clamped */
```

## NOTES

`long` is 64 bits on most 64-bit Unix systems but 32 bits on Windows and
on 32-bit targets (including wasm32). Use **strtoll()** or a fixed-width
type when the width matters.

The negative range of two's complement is one larger than the positive
range, so `|LONG_MIN|` does not fit in `long`. Implementations accumulate
the magnitude in an unsigned type and compare against a cutoff before each
multiply, so the arithmetic itself never overflows.

## SEE ALSO

atoi(3), sscanf(3), twos-complement(7), stdint.h(0p)
