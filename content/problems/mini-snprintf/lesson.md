### Functions with a variable number of arguments

`printf` takes as many arguments as its format string asks for. A
**variadic** function declares its fixed parameters, then `...`, and reads
the rest with the macros in `<stdarg.h>`:

```c
#include <stdarg.h>

int sum_ints(int count, ...)
{
    va_list ap;
    int total = 0;
    va_start(ap, count);              /* start after the last named parameter */
    for (int i = 0; i < count; i++)
        total += va_arg(ap, int);     /* fetch the next argument as an int */
    va_end(ap);                       /* always pair with va_start */
    return total;
}

sum_ints(3, 10, 20, 12);              /* 42 */
```

The function has **no way to know** how many arguments were passed, or what
their types are. Something has to tell it: a count, as above, a terminator
(`NULL` at the end of the list, as with `execl`), or a format string, as with
`printf`. If you get it wrong, say by asking for a `long long` when an `int`
was passed, the behaviour is undefined. That's why compilers check `printf`
format strings against their arguments (`-Wformat`), and why the format
string must never come from untrusted input.

### Default argument promotions

Arguments in the `...` part are **promoted** before they're passed:
`char`, `short` and `bool` become `int`, and `float` becomes `double`. So you
always fetch the promoted type: `va_arg(ap, int)` for a `%c` character,
`va_arg(ap, double)` for a float. `va_arg(ap, char)` is undefined behaviour.

To pass a `va_list` on to another function, as `printf` does with `vprintf`,
the receiving function takes a `va_list` parameter. That's why the libc has
`vsnprintf`, `vfprintf` and friends.

### snprintf's contract

`snprintf(buf, size, fmt, ...)` follows the bounded-buffer rules from
strlcpy: it writes at most `size - 1` characters plus a NUL, and **returns
the length the full output would have had**. That lets callers measure, then
allocate:

```c
int n = snprintf(NULL, 0, "%s-%d", name, id);   /* just measure */
char *s = malloc((size_t)n + 1);
snprintf(s, (size_t)n + 1, "%s-%d", name, id);
```

The clean way to implement it is a single output helper that stores a
character only if there's room for it and the NUL, but **counts it either
way**. Every conversion writes through the helper, so truncation is handled
in one place and the return value comes for free.

### Fields: width, flags and padding

`%5d` pads to a minimum width of 5 with spaces on the left. The `-` flag
pads on the right instead, and `0` pads with zeros, placed **between the
sign and the digits**:

```
printf("[%5d]",  -42)     [  -42]
printf("[%-5d]", -42)     [-42  ]
printf("[%05d]", -42)     [-0042]
```

Think of a number's output as four parts, any of them possibly empty: left
padding, sign, zero padding, digits. Digits come out of `% base` and
`/ base` backwards, as in itoa-base, and the magnitude of a negative `int`
must be taken in unsigned arithmetic, as before.

Parsing a format string is a small state machine: ordinary characters are
copied, and `%` starts a conversion spec of flags, then a width, then a
conversion letter.
