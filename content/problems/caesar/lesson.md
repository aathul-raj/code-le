### Characters are numbers

A `char` holds a small integer, and a character constant like `'a'` is just
a more readable way to write that integer: `'a'` is 97. So characters support
arithmetic:

```c
'a' + 1        /* 98, which is 'b' */
'z' - 'a'      /* 25: the position of z in the alphabet, counting from 0 */
'7' - '0'      /* 7: the value of a digit character */
'A' + 2        /* 67, which is 'C' */
```

This works because ASCII puts `'a'..'z'`, `'A'..'Z'` and `'0'..'9'` each in a
contiguous run. (The C standard guarantees it only for the digits, but every
machine you will meet uses ASCII or a superset of it.)

The usual move is to **turn a character into a position, compute with the
position, and turn it back**:

```c
int pos = c - 'a';          /* 0 .. 25 */
/* ...arithmetic on pos... */
c = (char)('a' + pos);
```

### Worked example: hex digit values

A related conversion, which you'll meet again and again: the value of a
hexadecimal digit character.

```c
int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;                       /* not a hex digit */
}
```

Range checks first, then subtract the start of the range. It never assumes
anything about characters outside the ranges it checked.

### <ctype.h>

The standard header `<ctype.h>` has `isalpha`, `isdigit`, `isupper`,
`islower`, `isspace`, `toupper` and `tolower`. They are handy, with one
serious trap, described next.

### The negative char trap

Text is often not ASCII. In UTF-8, 'é' is the two bytes 0xC3 0xA9, and any
byte from 0x80 up belongs to a non-ASCII character. On this machine, and on
x86 and most others, plain `char` is **signed**: those bytes are stored as
-61 and -87, not 195 and 169. That bites in two places:

1. **Indexing.** `counts[c - 'a']` with a byte of -61 indexes far before the
   array, which is undefined behaviour that quietly corrupts memory. Only
   compute an index **after** you've checked the range.
2. **ctype.** The `<ctype.h>` functions accept only values that fit in an
   `unsigned char`, or EOF. Passing a negative `char` is undefined behaviour,
   and some C libraries really do read outside their lookup table. The fix is
   a cast: `isalpha((unsigned char)s[i])`. (Characters read with `getchar`
   are already in range, which is why `wc` didn't need it.)

### Wrapping around

A shift that wraps around the alphabet is arithmetic modulo 26, and *shift*
may be negative. You already know what `%` does with negative numbers, and
how to get a modulo that never goes negative.
