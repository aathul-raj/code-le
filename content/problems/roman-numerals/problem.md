---
title: roman
summary: convert to and from canonical roman numerals
kind: fn
reviews: [strings, conditionals]
rating: 1150
minutes: 15
refs: [ascii, string.h]
---

## SYNOPSIS

```c
#include <stddef.h>

int to_roman(int n, char *buf, size_t cap);
int from_roman(const char *s);
```

## DESCRIPTION

Roman numerals use the letters `I V X L C D M` for 1, 5, 10, 50, 100, 500
and 1000. The **canonical** form of a number from 1 to 3999 is built one
decimal digit at a time, thousands first. Each digit 0-9 at each place is
written exactly as in this table (empty for 0):

```
          1    2     3      4    5    6     7      8       9
ones      I    II    III    IV   V    VI    VII    VIII    IX
tens      X    XX    XXX    XL   L    LX    LXX    LXXX    XC
hundreds  C    CC    CCC    CD   D    DC    DCC    DCCC    CM
thousands M    MM    MMM
```

So 1994 is `M` + `CM` + `XC` + `IV` = `MCMXCIV`.

**to_roman()** writes the canonical numeral for *n* into *buf* as a
NUL-terminated string. *cap* is the size of *buf* including the NUL; never
write past `buf[cap - 1]`.

**from_roman()** parses the NUL-terminated string *s*. It accepts *s* only
if *s* is **exactly the canonical form** of some number in 1..3999.
Everything else is rejected, including:

- too many repeats: `IIII`, `VV`, `XXXX`, `MMMM`;
- subtractive pairs the table doesn't use: `IC`, `IL`, `XM`, `VX`, `IIV`;
- digits out of order or mixed forms: `IXI`, `XCX`, `CMD`, `IVI`, `XIIX`;
- the empty string, lowercase letters, spaces, or any other character.

## RETURN VALUE

**to_roman()** returns the length of the numeral (not counting the NUL), or
-1 if *n* is outside 1..3999 or the numeral and its NUL do not fit in *cap*
bytes.

**from_roman()** returns the value, or -1 if *s* is not canonical.

## EXAMPLES

```
to_roman(1994, buf, 16)   -> "MCMXCIV", returns 7
to_roman(4, buf, 16)      -> "IV", returns 2
to_roman(0, buf, 16)      -> -1
to_roman(8, buf, 4)       -> -1      ("VIII" needs 5 bytes)
from_roman("MCMXCIV")     -> 1994
from_roman("MMMCMXCIX")   -> 3999
from_roman("IIII")        -> -1
from_roman("IC")          -> -1      (99 is XCIX)
```

## CONSTRAINTS

- The longest canonical numeral is 15 characters (3888).
- On failure, *buf* contents are unspecified but must not be overrun.
