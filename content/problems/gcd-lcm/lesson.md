### Repeating work

C has three loops. **while** checks its condition before each pass:

```c
int n = 5;
while (n > 0) {
    printf("%d\n", n);
    n = n - 1;          /* without this the loop never ends */
}
```

**for** puts the three parts of a counting loop on one line: setup,
condition, and the step that runs after each pass. These two are the same:

```c
for (int i = 0; i < 10; i++) { body }

int i = 0;
while (i < 10) { body  i++; }
```

`i++` adds one to `i`. `i += 3` adds three, and `i -= 3`, `i *= 3` and
`i /= 3` work the same way. **do { } while (cond);** runs its body once before
checking. Inside any loop, `break;` leaves the loop immediately and
`continue;` skips to the next pass.

### How to write a loop that is right

Programmers who write loops that work the first time think about two things,
whether or not they say them out loud:

1. **An invariant**: a statement that is true before the first pass and
   stays true after every pass. When the loop stops, the invariant plus the
   reason it stopped should give you the answer.
2. **Progress**: something that strictly shrinks on every pass and can't
   shrink forever, which proves the loop ends.

### Worked example: summing digits

Sum the decimal digits of a non-negative number: 1234 gives 10.

```c
int digit_sum(int n)            /* n >= 0 */
{
    int sum = 0;
    /* invariant: sum + (digit sum of n) == digit sum of the original n */
    while (n > 0) {
        sum += n % 10;          /* move the last digit into sum... */
        n /= 10;                /* ...and remove it from n */
    }
    /* loop ended, so n == 0, whose digit sum is 0: sum is the answer */
    return sum;
}
```

Check the invariant: at the start `sum` is 0 and *n* is the original, so it
holds. Each pass moves one digit from *n* to *sum*, so it still holds. Progress:
*n* gets about ten times smaller every pass, so the loop ends. When it does,
`n == 0`, and the invariant says `sum` is the whole answer.

Notice the arguments are copies, so the function is free to use *n* as its
working variable without changing anything in the caller.

### Order of operations can overflow

`int` tops out at 2147483647. If a calculation's **intermediate** value goes
past that, the result is wrong (for signed integers it is actually worse than
wrong, as a later problem explains), even if the final answer would have fit.
When you have a choice, **divide before you multiply**:
`a / g * b` keeps the numbers small, while `a * b / g` builds a huge
intermediate first. Both equal the same thing mathematically when *g*
divides *a*.

### Absolute values

`abs()` from `<stdlib.h>` returns |x|, or write `x < 0 ? -x : x`. That second
form uses the **conditional operator** `cond ? a : b`, an expression whose
value is *a* if *cond* is true and *b* otherwise.
