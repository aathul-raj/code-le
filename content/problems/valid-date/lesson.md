### Making decisions

Comparisons produce an `int`: 1 if true, 0 if false.

```
a == b    equal                a != b    not equal
a <  b    less than            a <= b    less than or equal
a >  b    greater than         a >= b    greater than or equal
```

Note the double `==`. A single `=` is assignment, and `if (x = 5)` assigns 5
and is then always true. The compiler usually warns about it. Read the
warnings.

**if** runs a statement only when its condition is non-zero. Chains of
`else if` test conditions in order, and the first true one wins:

```c
if (temp < 0)
    printf("freezing\n");
else if (temp < 20)
    printf("cool\n");
else
    printf("warm\n");
```

Use braces `{ }` when a branch holds more than one statement. Many
programmers use them always.

### Combining conditions

```
a && b    true if both are true
a || b    true if at least one is true
!a        true if a is false
```

`&&` and `||` **short-circuit**: they evaluate the right side only if they
still need it. In `b != 0 && a % b == 0`, the division never happens when *b*
is 0, so the condition is safe to write. Short-circuiting is a guarantee you
can rely on, and C code relies on it everywhere.

`&&` binds tighter than `||`, so `a || b && c` means `a || (b && c)`. Add
parentheses whenever you combine them. They cost nothing and nobody has to
remember the rule.

### bool

`#include <stdbool.h>` gives you the type `bool` and the constants `true` (1)
and `false` (0). A comparison can be returned directly: `return x > 0;` is
better than `if (x > 0) return true; else return false;`.

### switch

When one value selects between many fixed cases, `switch` is clearer than a
chain of `if`s:

```c
switch (n) {
case 1:
case 2:
    return 10;      /* n is 1 or 2 */
case 3:
    return 20;
default:
    return -1;      /* anything else */
}
```

Execution jumps to the matching `case` label and runs on from there,
**falling through** into the next label's code unless something stops it.
That is how `case 1:` and `case 2:` share one statement above. When a case
doesn't `return`, end it with `break;`, or it runs straight into the next
case's code too.

### Worked example: validating before computing

A related function: which quarter of the year does a month fall in? Months
1-3 are Q1, 4-6 are Q2 and so on, and anything else is invalid.

```c
int quarter_of(int month)
{
    if (month < 1 || month > 12)    /* reject bad input first */
        return 0;
    return (month - 1) / 3 + 1;    /* integer division groups by 3 */
}
```

The shape is worth copying: **handle invalid input first and return early**,
then compute the normal case with nothing else to worry about. A function
can also call another function you wrote. If one function already answers
part of the question, use it instead of repeating its logic.

### Turning a rule with exceptions into code

"Divisible by" is `x % n == 0`. A rule with exceptions can be checked from
the most specific case to the most general, returning as soon as one
matches. It can also be written as a single boolean expression. Try both
and keep the one you can read more easily.
