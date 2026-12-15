### Undefined behaviour

The C standard describes an abstract machine, and for some operations it says
the behaviour is **undefined**: the program has no meaning at all once one of
them runs. It's not "some value" and it's not "crashes". *Anything*, and
that includes the program appearing to work. The ones you have already met:

- reading or writing outside an array;
- following a NULL or dangling pointer;
- **signed integer overflow**: an `int` or `int64_t` result outside its
  range, including `INT_MIN / -1` and `-INT_MIN`;
- shifting by a negative amount, or by at least the width of the type;
- passing a negative `char` to `<ctype.h>`.

Unsigned arithmetic **never** overflows in this sense. It wraps modulo 2^N,
by definition.

### Why "it wraps on my machine" isn't good enough

The hardware does wrap signed numbers around. But the **optimiser** reasons
about the abstract machine, where overflow can't happen, because a program
that overflows has no meaning anyway. So it may delete code that could only
matter if overflow happened:

```c
int will_wrap(int x)
{
    return x + 1 < x;     /* "x + 1 is always bigger than x" */
}
```

GCC and Clang compile this to `return 0;`. Checks written as "do the
operation, then see whether the result looks wrapped" are exactly this
pattern. They can be removed, and they are, depending on the compiler, the
optimisation level and the surrounding code. The bug then appears in release
builds only, and disappears the moment you add a `printf` to look at it.

### Check before you compute

The fix is to ask whether the operation **would** overflow, using arithmetic
that can't. Rearrange the inequality so the risky operation moves to the
side where it's safe:

```
a + b > MAX    is the same as    a > MAX - b     (when b > 0, MAX - b can't overflow)
a + b < MIN    is the same as    a < MIN - b     (when b < 0, MIN - b can't overflow)
```

Worked example, a checked 32-bit add that reports failure:

```c
#include <stdbool.h>
#include <stdint.h>

/* Stores a + b in *out and returns true, or returns false if it would overflow. */
bool checked_add(int32_t a, int32_t b, int32_t *out)
{
    if (b > 0 && a > INT32_MAX - b) return false;
    if (b < 0 && a < INT32_MIN - b) return false;
    *out = a + b;          /* now provably in range */
    return true;
}
```

Only one of the two conditions can matter for any given sign of *b*, and if
*b* is 0 nothing can overflow. Subtraction works the same way, with the
inequalities mirrored. Don't rewrite `a - b` as `a + (-b)`: negating *b* is
itself an overflow when *b* is the minimum value.

### Multiplication: work with magnitudes

Signs make multiplication checks messy. Instead, take both magnitudes in the
unsigned type (where `|INT64_MIN|` = 2^63 fits, as in the last problem), and
decide the result's sign separately. For unsigned *x*, *y* and a limit *L*,
with *y* ≠ 0:

```
x * y > L    exactly when    x > L / y        (integer division)
```

Each side of that is computed without overflow, and integer division rounds
the right way for this to be exact. The limit depends on the sign of the
result, because the range is lopsided: a positive result may reach
2^63 - 1, a negative one 2^63.

### A toolchain wrinkle

On this site's compiler, `INT64_MIN` is currently defined with an unsigned
type, which would quietly turn your comparisons unsigned. Spell the minimum
as `(-INT64_MAX - 1)`, which is a signed `int64_t` everywhere.
