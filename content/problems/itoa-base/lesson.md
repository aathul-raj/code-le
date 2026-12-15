### How negative numbers are stored

An `N`-bit unsigned integer stores 0 to 2^N - 1 in plain binary. Signed
integers on every machine you'll meet (and, since C23, by the standard's own
rules) use **two's complement**: the same bit patterns, except that the top
bit is worth **-2^(N-1)** instead of +2^(N-1). For 8 bits:

```
bits        unsigned   signed (int8_t)
0000 0000        0          0
0000 0001        1          1
0111 1111      127        127      INT8_MAX
1000 0000      128       -128      INT8_MIN   (top bit = -128)
1000 0001      129       -127
1111 1111      255         -1      (-128 + 127)
```

Two consequences matter every day:

1. **Converting between a signed type and the unsigned type of the same width
   keeps the bits.** `(uint8_t)-1` is 255, and `(uint64_t)-1` is
   `UINT64_MAX`. Conversion *to* unsigned is defined by the standard as
   "add or subtract 2^N until it fits", which comes out the same.
2. **The range is lopsided.** There's one more negative value than positive
   ones: -128 to 127, or -2^63 to 2^63 - 1 for `int64_t`. So the most
   negative value **has no positive counterpart**. `-INT64_MIN` would be
   2^63, which an `int64_t` can't hold.

Negating `INT64_MIN` is **signed overflow**, which C leaves undefined (the
next problem is about exactly that). In practice it usually wraps right back
to `INT64_MIN`, still negative, and code that did `if (x < 0) x = -x;` and
then assumed `x >= 0` goes off the rails.

### Taking a magnitude safely

The magnitude `|x|` of every `int64_t` fits in a `uint64_t`, since 2^63 is
less than 2^64. So convert first, then negate in unsigned arithmetic, where
wrapping is defined:

```c
uint64_t mag = x < 0 ? 0 - (uint64_t)x : (uint64_t)x;
```

For `x = -5`: `(uint64_t)-5` is 2^64 - 5, and `0 - (2^64 - 5)` wraps to 5.
For `INT64_MIN`: `(uint64_t)INT64_MIN` is 2^63, and `0 - 2^63` wraps to 2^63,
which is the correct magnitude. No overflow anywhere.

### Worked example: digits of a number, backwards

Repeated `% base` and `/ base` peel off digits **least significant first**:

```c
/* writes the decimal digits of v into out, reversed; returns how many */
int digits_reversed(uint32_t v, char out[11])
{
    int n = 0;
    do {
        out[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v != 0);       /* do/while: 0 still produces one digit */
    return n;
}
```

`digits_reversed(1203, buf)` stores `'3' '0' '2' '1'`. To print the number,
emit them in reverse. A `uint32_t` has at most 10 decimal digits, and a
`uint64_t` in base 2 has at most 64, so a small local array is always big
enough.

For bases above 10, index a string of digit characters:
`"0123456789abcdefghijklmnopqrstuvwxyz"[d]` is the character for digit *d*.

### Check the size before writing

When a caller gives you a buffer and its size *cap*, work out how many bytes
you need **first**: digits, plus a sign, plus the NUL. Compare that with
*cap*, and write only once you know it fits. Failing halfway through, with
bytes already written past the end, is too late.
