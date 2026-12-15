---
title: frac_add
summary: exact fractions as a struct that always stays in lowest terms
kind: fn
introduces: [structs]
reviews: [pointers, loops, int-division]
rating: 1250
minutes: 25
refs: []
reading:
  - { title: "Beej's Guide to C: structs", url: "https://beej.us/guide/bgc/html/split/structs.html" }
takeaway: "A struct is a value you can copy, pass and return like an int; give it an invariant (here, lowest terms with a positive denominator) and make every function that creates one restore it."
---

## SYNOPSIS

```c
#include "problem.h"

struct frac {
    int num;   /* numerator */
    int den;   /* denominator: always > 0 in a normalised fraction */
};

struct frac frac_make(int num, int den);
void        frac_reduce(struct frac *f);
struct frac frac_add(struct frac a, struct frac b);
struct frac frac_mul(struct frac a, struct frac b);
int         frac_cmp(struct frac a, struct frac b);
```

`problem.h` is provided and already declares all of this. `#include` it
rather than writing the struct yourself.

## DESCRIPTION

A `struct frac` is **normalised** when:

1. `den > 0`, so the sign lives in the numerator;
2. `num` and `den` have no common factor greater than 1 (lowest terms);
3. zero is always `0/1`.

Every fraction these functions return or produce is normalised. Arguments
passed to **frac_add()**, **frac_mul()** and **frac_cmp()** are always
normalised.

**frac_make()** returns the normalised form of *num*/*den*. *den* is never 0.

**frac_reduce()** normalises the fraction *\*f* in place. `f->den` is never
0.

**frac_add()** and **frac_mul()** return the normalised sum and product.

**frac_cmp()** returns -1 if *a* < *b*, 0 if they are equal, and 1 if
*a* > *b*.

## RETURN VALUE

As described. Every numerator and denominator given to these functions lies
in `-1000000 .. 1000000`, and every result the tests ask for fits in an
`int` **after** normalisation. Intermediate products like
`a.num * b.den` do **not** always fit in an `int`: compute them in
`long long`, which holds at least ±9.2 × 10^18.

## EXAMPLES

```
frac_make(2, 4)                   ->  1/2
frac_make(3, -6)                  -> -1/2
frac_make(0, -5)                  ->  0/1
frac_add({1, 2}, {1, 3})          ->  5/6
frac_add({1, 2}, {-1, 2})         ->  0/1
frac_mul({2, 3}, {3, 4})          ->  1/2
frac_cmp({1, 3}, {1, 2})          -> -1
struct frac f = {10, -4};
frac_reduce(&f);                       f is {-5, 2}
```

## CONSTRAINTS

- No floating point: `1/3` is not a double.
