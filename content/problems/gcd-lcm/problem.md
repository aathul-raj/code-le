---
title: gcd
summary: greatest common divisor and least common multiple, the way Euclid did it
kind: fn
introduces: [loops]
reviews: [functions, int-division, conditionals]
rating: 700
minutes: 20
refs: []
reading:
  - { title: "Wikipedia: Euclidean algorithm", url: "https://en.wikipedia.org/wiki/Euclidean_algorithm" }
takeaway: "Design a loop around what stays true on every iteration (here, the gcd of the pair never changes) and a quantity that shrinks every time, so you know both that the answer is right and that the loop ends."
---

## SYNOPSIS

```c
int gcd(int a, int b);
int lcm(int a, int b);
```

## DESCRIPTION

**gcd()** returns the **greatest common divisor** of *a* and *b*: the
largest positive integer that divides both. The sign of the inputs doesn't
matter, so `gcd(-12, 18)` is 6. By convention `gcd(a, 0)` is `|a|`, and so
`gcd(0, 0)` is 0.

**lcm()** returns the **least common multiple** of *a* and *b*: the smallest
positive integer that both divide. If either is 0, it returns 0. Signs don't
matter here either: `lcm(-4, 6)` is 12.

Two facts are all the mathematics you need:

1. **Euclid's rule.** For any *b* ≠ 0, `gcd(a, b) == gcd(b, a % b)`.
   Anything that divides *a* and *b* also divides `a - q*b`, the remainder,
   and the other way round, so the two pairs have exactly the same common
   divisors. The numbers shrink each time, until the second one is 0.
2. **gcd times lcm.** For positive *a* and *b*,
   `gcd(a, b) * lcm(a, b) == a * b`.

## RETURN VALUE

The gcd or lcm, never negative. The inputs are never `INT_MIN`. The tests
only ask for an **lcm** whose value fits in an `int`. The product `a * b`
might not fit, though, even when the lcm does.

## EXAMPLES

```
gcd(12, 18)           -> 6
gcd(-12, 18)          -> 6
gcd(7, 0)             -> 7
gcd(0, 0)             -> 0
lcm(4, 6)             -> 12
lcm(-4, 6)            -> 12
lcm(0, 5)             -> 0
lcm(65536, 65536)     -> 65536
```

## CONSTRAINTS

- Each call must finish quickly for any arguments. Repeatedly subtracting
  the smaller number from the larger is correct, but `gcd(2147483647, 1)`
  would then take two billion steps.
