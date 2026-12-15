### Functions

A function is a named piece of code that takes some values and gives one
back. You already wrote one, `main`. Here is another:

```c
int area(int width, int height)
{
    return width * height;
}
```

- `int` before the name is the **return type**: the kind of value it gives
  back.
- `width` and `height` are **parameters**, each with its type. They behave
  like local variables whose first value is supplied by the caller.
- `return` ends the function and hands back the value of its expression.

**Calling** it means writing its name with arguments: `area(3, 4)` is an
expression whose value is 12, so you can write `int a = area(3, 4);` or
`printf("%d\n", area(3, 4));`.

Every argument arrives as a **copy**. If `area` assigned to `width`, the
caller's variable would not change. A function can only influence the outside
world through its return value (until we get to pointers).

### Variables and int

```c
int n = 17;       /* declare a variable of type int, starting at 17 */
n = n - 3;        /* assign a new value: 14 */
int half = n / 2; /* 7 */
```

`int` holds whole numbers. On this machine it is 32 bits, so it ranges from
-2147483648 (`INT_MIN`) to 2147483647 (`INT_MAX`). A variable declared inside
a function exists only while that function runs.

### What / and % really do

For ints, `/` is **integer division: it throws the fractional part away**.
It does not round to the nearest whole number, and it does not round down.
It **truncates toward zero**:

```
 7 / 2  ->  3      (3.5, truncated)
-7 / 2  -> -3      (-3.5, truncated toward zero, which is up)
```

`%` is the remainder, defined so that this identity always holds:

```
(a / b) * b + a % b == a
```

So the remainder takes the **sign of the left operand**, *a*:

```
 7 %  2  ->  1
-7 %  2  -> -1      because (-3) * 2 + (-1) == -7
 7 % -2  ->  1
```

For non-negative numbers this is exactly what you expect, which is why the
trap stays hidden until a negative number shows up. "Is *n* odd?" written as
`n % 2 == 1` is false for -3, because `-3 % 2` is -1.

### Worked example: rounding up

A related task: divide *a* by a positive *b*, rounding **up**. Seven items in
boxes of two need four boxes. For a non-negative *a*, truncation already
rounded down, so round up only if there was something left over:

```c
int ceil_div(int a, int b)   /* b > 0 */
{
    int q = a / b;
    if (a % b > 0)      /* a leftover means the true quotient was above q */
        q = q + 1;
    return q;
}
```

What about a negative *a*? Take `ceil_div(-7, 2)`. Truncation gives -3, which
is already the rounded-up answer (-3.5 rounded up), and the remainder is -1,
not positive, so the code correctly leaves -3 alone. The general idea is:
**truncation moved the quotient toward zero; work out from the signs whether
that was the direction you wanted, and correct by one if not.** The remainder
tells you whether there was anything to round at all.

For floor division you want to round toward minus infinity. Think about when
truncating toward zero is *not* the same as rounding down, and what the signs
of the remainder and of *b* look like in exactly those cases.
