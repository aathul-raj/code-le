---
title: url_decode
summary: percent-decode a URL component in place
kind: fn
reviews: [chars, pointer-arith]
rating: 1150
minutes: 15
refs: [ascii, ctype.h]
---

## SYNOPSIS

```c
#include <stddef.h>

ptrdiff_t url_decode(char *s, int plus_is_space);
```

## DESCRIPTION

**url_decode()** decodes the NUL-terminated string *s* **in place** and
NUL-terminates the result.

- `%` followed by **two hex digits** (`0`-`9`, `a`-`f`, `A`-`F`) is replaced
  by the byte with that value: `%41` becomes `A`, `%e2%82%ac` becomes the
  three bytes `E2 82 AC`.
- If *plus_is_space* is nonzero, `+` becomes a space (the
  `application/x-www-form-urlencoded` convention for query strings).
  Otherwise `+` is left alone. An encoded `%2B` always decodes to `+`, never
  to a space.
- Every other byte is copied unchanged.

Decoding is a **single pass**: a decoded byte is never decoded again. So
`%2541` decodes to `%41`, not `A`.

A `%` that is not followed by two hex digits (`%G1`, `%4`, `%` at the end,
`%4%41`) makes the input **malformed**.

`%00` decodes to a NUL byte. That is legal, so the result may contain NUL
bytes before its end; the return value, not **strlen**(3), gives its
length.

## RETURN VALUE

The length of the decoded string (not counting the terminating NUL), or
-1 if *s* is malformed, in which case the contents of *s* are unspecified
(but nothing past its original terminating NUL is written).

## EXAMPLES

```
"hello%20world"        plus 0   -> "hello world"   returns 11
"a+b%2Bc"              plus 1   -> "a b+c"         returns 5
"a+b%2Bc"              plus 0   -> "a+b+c"         returns 5
"%e2%82%AC"            plus 0   -> "\xe2\x82\xac"  returns 3
"100%"                 plus 0   -> -1
"%G1"                  plus 0   -> -1
"%2541"                plus 0   -> "%41"           returns 3
```

## CONSTRAINTS

- No allocation. The input may contain any byte values, including
  `0x80`-`0xFF`.
