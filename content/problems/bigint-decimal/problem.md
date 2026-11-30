---
title: big_add, big_mul
summary: add and multiply arbitrarily long decimal strings
kind: fn
topics: [math, strings, algorithms]
difficulty: 3
minutes: 25
refs: [ascii, string.h]
---

## SYNOPSIS

```c
char *big_add(const char *a, const char *b, char *out);
char *big_mul(const char *a, const char *b, char *out);
```

## DESCRIPTION

*a* and *b* are non-negative integers written as NUL-terminated strings of
decimal digits `0`-`9`. Each has at least one digit, and either may have
**leading zeros**: `"007"` means 7 and `"000"` means 0. There is no sign,
no whitespace, and no other character.

**big_add()** writes the decimal representation of `a + b` to *out*.
**big_mul()** writes the decimal representation of `a * b` to *out*.

The result is written in canonical form: **no leading zeros**, and zero is
written as `"0"`. It starts at `out[0]` and is NUL-terminated.

The caller provides *out* with room for exactly

```
big_add:  max(strlen(a), strlen(b)) + 2   bytes
big_mul:  strlen(a) + strlen(b) + 1       bytes
```

which is always enough. You may use all of those bytes as scratch space while
computing, but never write beyond them. *out* never overlaps *a* or *b*.

## RETURN VALUE

Both functions return *out*.

## EXAMPLES

```
big_add("999", "1", out)            -> "1000"
big_add("0042", "8", out)           -> "50"
big_add("0", "000", out)            -> "0"
big_mul("12", "34", out)            -> "408"
big_mul("99", "99", out)            -> "9801"
big_mul("123456789", "0", out)      -> "0"
big_mul("0010", "0010", out)        -> "100"
```

## CONSTRAINTS

- Each input has 1 to 1000 digits.
- No allocation is needed; the stack and *out* are enough.
