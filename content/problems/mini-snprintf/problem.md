---
title: mini_snprintf
summary: a small snprintf with %d %u %x %s %c, width and flags
kind: fn
introduces: [variadics]
reviews: [bounded-buffers, twos-complement, state-machines, strings]
rating: 2200
minutes: 30
refs: [printf, twos-complement]
reading:
  - { title: "cppreference: variadic arguments (stdarg.h)", url: "https://en.cppreference.com/w/c/variadic" }
takeaway: "A variadic function trusts its caller to describe the arguments (with a format string, a count or a terminator) and must fetch each with its promoted type: char and short arrive as int, float as double."
---

## SYNOPSIS

```c
#include <stddef.h>
#include <stdarg.h>

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...);
```

## DESCRIPTION

**mini_snprintf()** formats its arguments according to *fmt*, like
**snprintf**(3), but supports only a subset of conversions.

Characters of *fmt* other than `%` are copied unchanged. A conversion
specification has the form:

```
%[flags][width]conversion
```

- **flags**: zero or more of `-` and `0`, in any order.
  - `-` left-justifies the value within the field (pads with spaces on the
    right).
  - `0` pads numeric conversions (`d`, `u`, `x`) on the left with zeros
    instead of spaces. The zeros go **after the sign**: `%05d` of -42 is
    `-0042`. `0` is ignored if `-` is also present, and ignored for `s`
    and `c` (they pad with spaces).
- **width**: an optional decimal number, the minimum field width. If the
  converted value is shorter, it is padded (on the left by default). A
  value longer than the width is never truncated.
- **conversion**:

```
d    int, signed decimal
u    unsigned int, decimal
x    unsigned int, lowercase hexadecimal, no prefix
s    const char *, the string; NULL prints as "(null)"
c    int, converted to unsigned char, one character (may be '\0')
%    a literal '%' (written exactly as "%%", no flags or width)
```

There are no precisions, length modifiers (`l`, `ll`, ...) or other
conversions; *fmt* never contains them.

**Buffer semantics** are those of **snprintf**: *cap* is the size of *buf*.
At most `cap - 1` characters are stored, followed by a NUL, so *buf* is
always NUL-terminated when `cap > 0`. Output beyond that is discarded but
still **counted**. When *cap* is 0, nothing is written and *buf* may be
NULL.

## RETURN VALUE

The number of characters the complete output has (not counting the NUL),
whether or not it fit. Output was truncated if and only if the return
value is `>= cap`.

## EXAMPLES

```
mini_snprintf(b, 64, "%d|%5d|%-5d|", 42, 42, 42)  -> "42|   42|42   |"   returns 15
mini_snprintf(b, 64, "%05d %x", -42, 255)         -> "-0042 ff"           returns 8
mini_snprintf(b, 64, "[%3c][%-4s]", 'a', "hi")    -> "[  a][hi  ]"        returns 11
mini_snprintf(b, 64, "100%%")                     -> "100%"               returns 4
mini_snprintf(b, 4, "%s", "hello")                -> "hel"                returns 5
mini_snprintf(NULL, 0, "%d", 12345)               ->                      returns 5
```

## CONSTRAINTS

- Do not call any **printf** family function.
- `int` is 32 bits on the target. Every `int` and `unsigned int` value must
  work, including `INT_MIN`.
- Widths are at most 1000.
