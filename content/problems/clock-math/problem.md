---
title: floor_div
summary: division that rounds down, a modulo that never goes negative, and a 24-hour clock
kind: fn
introduces: [functions, int-division]
reviews: [program]
rating: 500
minutes: 20
refs: []
reading:
  - { title: "cppreference: arithmetic operators (division and remainder)", url: "https://en.cppreference.com/w/c/language/operator_arithmetic" }
takeaway: "C's / truncates toward zero and % keeps the sign of the left operand, so for negative numbers you build floor division yourself: adjust when the remainder and the divisor have opposite signs."
---

## SYNOPSIS

```c
int floor_div(int a, int b);
int floor_mod(int a, int b);
int clock_add(int hour, int delta);
```

## DESCRIPTION

This time you don't write a whole program. You write three **functions**,
and the tests call them with many different arguments and check what they
return.

**floor_div()** returns *a* divided by *b*, **rounded down** (toward minus
infinity): the largest integer *q* such that *q* × *b* ≤ *a* when *b* is
positive, or ≥ *a* when *b* is negative. Mathematicians write this
⌊*a* / *b*⌋.

**floor_mod()** returns the remainder that goes with **floor_div()**:

```
floor_mod(a, b) == a - b * floor_div(a, b)
```

It is always 0 or has the same sign as *b*. For a positive *b* that means
it lies in `0 .. b-1`.

**clock_add()** answers "what does a 24-hour clock show *delta* hours after
*hour*?". *hour* is in `0 .. 23`, *delta* may be negative (hours before), and
the result is in `0 .. 23`.

## RETURN VALUE

As described. The arguments always satisfy: *b* is not 0; *a* and *b* are
never `INT_MIN` and -1 together (that quotient doesn't fit in an `int`);
*hour* is in `0 .. 23`; *delta* is in `-1000000000 .. 1000000000`.

## EXAMPLES

```
floor_div(7, 2)     ->  3        floor_mod(7, 2)     ->  1
floor_div(-7, 2)    -> -4        floor_mod(-7, 2)    ->  1
floor_div(7, -2)    -> -4        floor_mod(7, -2)    -> -1
floor_div(-7, -2)   ->  3        floor_mod(-7, -2)   -> -1
floor_div(-6, 3)    -> -2        floor_mod(-6, 3)    ->  0
clock_add(22, 5)    ->  3
clock_add(2, -5)    -> 21
```

## CONSTRAINTS

- Only integer arithmetic: no floating point and no `<math.h>`.
- You may call your own functions from each other.
