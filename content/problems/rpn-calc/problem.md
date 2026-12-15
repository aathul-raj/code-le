---
title: rpn
summary: evaluate reverse polish expressions in wrapping 64-bit arithmetic
kind: prog
reviews: [undefined-behavior, stdin, conversions]
rating: 1550
minutes: 25
refs: [twos-complement, stdint.h, printf]
---

## SYNOPSIS

```
rpn < expressions
```

## DESCRIPTION

Each line of stdin is one **reverse Polish** expression. Tokens are separated
by one or more spaces or tabs. Evaluate each line on a fresh, empty stack of
`int64_t` values and print one line of output for it. A line that contains no
tokens (empty, or only spaces and tabs) prints nothing. The last line counts
even if it has no trailing newline.

Tokens:

```
integer   an optional + or - followed by one or more decimal digits, and
          nothing else; its value must fit in int64_t. Push it.
+ - * / % pop b (the top), then pop a; push a OP b
dup       push a copy of the top value
swap      exchange the top two values
drop      pop and discard the top value
```

Arithmetic wraps modulo 2^64 in two's complement: `9223372036854775807 1 +`
is `-9223372036854775808`. `/` truncates toward zero and `%` takes the sign of
*a*, as in C. The one quotient that does not fit,
`-9223372036854775808 -1 /`, wraps to `-9223372036854775808`, and the
matching `%` is `0`.

If evaluation succeeds and exactly one value is left, print it in decimal.
Otherwise print the **first** error encountered, and evaluate nothing more on
that line:

```
error: bad token TOKEN      TOKEN is not an operator or an in-range integer
error: stack underflow      an operator needs more values than the stack has
error: division by zero     / or % with b == 0
error: N values left        the line ended with N != 1 values (N may be 0)
```

*TOKEN* is printed exactly as it appeared.

## EXAMPLES

```
3 4 + 2 *                 ->  14
-3 -4 -                   ->  1
7 -2 /                    ->  -3
-7 2 %                    ->  -1
1 2 3                     ->  error: 3 values left
5 0 /                     ->  error: division by zero
2 dup *  swap             ->  error: stack underflow
12abc                     ->  error: bad token 12abc
```

## CONSTRAINTS

- Lines are at most 1000 bytes. Input is printable ASCII plus spaces, tabs
  and newlines.
- Signed overflow is undefined behaviour in C. Your program must not rely on
  it, and some targets trap on `INT64_MIN / -1`.
- `long` is 32 bits on the target. Use `int64_t` and print with `%lld` and a
  `(long long)` cast, or `PRId64`.
- The target's call stack is only 8 KiB. Keep large arrays static or on the
  heap.
