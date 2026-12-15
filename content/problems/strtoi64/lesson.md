### Input is hostile until proven otherwise

Parsing is where untrusted bytes enter your program: config files, network
packets, command-line arguments, user forms. A good parser has a precise
contract:

1. **It accepts exactly a defined grammar.** Not "roughly numbers".
2. **It reports how much it consumed**, so the caller can decide whether
   trailing junk (`"42abc"`) is an error.
3. **It tells "nothing parsed" apart from a valid result.** `"0"` and `""`
   and `"abc"` must not all look like 0.
4. **It never invokes undefined behaviour**, whatever the input. In
   particular, overflow is detected *before* the arithmetic that would
   overflow.

`atoi` fails rules 2, 3 and 4: `atoi("abc")` is 0, `atoi("99999999999")` is
undefined behaviour, and you can't tell where it stopped. Never use it on
input you don't control. `strtol` and its siblings follow all four rules,
through an *endptr* out-parameter and a clamped result on overflow.

### Detecting overflow before it happens

Accumulating digits is `acc = acc * base + d`. That overflows exactly when
`acc * base + d > LIMIT`. Rearrange it so nothing overflows: with integer
division,

```
acc * base + d > LIMIT
    exactly when   acc > LIMIT / base,
    or             acc == LIMIT / base  and  d > LIMIT % base
```

This is the classic BSD `strtol` technique: compute the **cutoff**
(`LIMIT / base`) and the **cutoff digit** (`LIMIT % base`) once, before the
loop.

Worked example, a related task: parse a non-negative decimal `uint32_t`
strictly. The whole string must be digits, and the value must fit.

```c
#include <stdbool.h>
#include <stdint.h>

bool parse_u32(const char *s, uint32_t *out)
{
    const uint32_t cutoff = UINT32_MAX / 10, cutdigit = UINT32_MAX % 10;
    uint32_t acc = 0;
    const char *p = s;

    if (*p < '0' || *p > '9')
        return false;                       /* no digits at all */
    for (; *p >= '0' && *p <= '9'; p++) {
        uint32_t d = (uint32_t)(*p - '0');
        if (acc > cutoff || (acc == cutoff && d > cutdigit))
            return false;                   /* would exceed UINT32_MAX */
        acc = acc * 10 + d;
    }
    if (*p != '\0')
        return false;                       /* trailing junk */
    *out = acc;                             /* touch *out only on success */
    return true;
}
```

### Signed results: accumulate the magnitude

For a signed result, the negative range is one bigger than the positive one:
`int64_t` goes down to -2^63 but only up to 2^63 - 1. If you accumulate a
*negative* number, or accumulate positively and negate at the end, one of
the two extremes overflows. Instead, accumulate the **magnitude** in the
unsigned type of the same width, where 2^63 fits, with the limit chosen by
the sign: 2^63 - 1 for positive numbers, 2^63 for negative ones.

Converting back: for a positive result the magnitude fits, so cast it. For
a negative one, negate in unsigned arithmetic, where it wraps (well
defined), then convert: `(int64_t)(0 - acc)`. For `acc` = 2^63 that's the
bit pattern of `INT64_MIN`. (The conversion is implementation-defined before
C23 and two's complement everywhere in practice.) `-(int64_t)acc` would be
undefined for exactly that value.

### Reading digits in any base

Digits `'0'`-`'9'` are 0-9, and letters `'a'`-`'z'` or `'A'`-`'Z'` are
10-35. Write a helper that returns a large number (say 99) for any other
character. Then `digit(c) < base` is the single test for "is this a digit
in this base", and it works for every base from 2 to 36.
