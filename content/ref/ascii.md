---
title: ascii(7)
summary: the ASCII character set, in octal, decimal and hex
---

## DESCRIPTION

ASCII is a 7-bit code. Bytes `0x00`-`0x1f` and `0x7f` are **control
characters**. `0x20` (space) through `0x7e` (`~`) are **printable**.

```
Hex  Char   Hex  Char   Hex  Char   Hex  Char   Hex  Char   Hex  Char
20   SPC    30   0      40   @      50   P      60   `      70   p
21   !      31   1      41   A      51   Q      61   a      71   q
22   "      32   2      42   B      52   R      62   b      72   r
23   #      33   3      43   C      53   S      63   c      73   s
24   $      34   4      44   D      54   T      64   d      74   t
25   %      35   5      45   E      55   U      65   e      75   u
26   &      36   6      46   F      56   V      66   f      76   v
27   '      37   7      47   G      57   W      67   g      77   w
28   (      38   8      48   H      58   X      68   h      78   x
29   )      39   9      49   I      59   Y      69   i      79   y
2a   *      3a   :      4a   J      5a   Z      6a   j      7a   z
2b   +      3b   ;      4b   K      5b   [      6b   k      7b   {
2c   ,      3c   <      4c   L      5c   \      6c   l      7c   |
2d   -      3d   =      4d   M      5d   ]      6d   m      7d   }
2e   .      3e   >      4e   N      5e   ^      6e   n      7e   ~
2f   /      3f   ?      4f   O      5f   _      6f   o      7f   DEL
```

Useful control codes:

```
00 NUL '\0'   07 BEL '\a'   08 BS '\b'    09 HT '\t'
0a LF  '\n'   0b VT  '\v'   0c FF '\f'    0d CR '\r'    1b ESC
```

## HANDY FACTS

- `'0'`-`'9'` are `0x30`-`0x39`, so `c - '0'` gives a digit's value.
- Upper and lower case letters differ by one bit, `0x20`: `c | 0x20` lowercases
  a letter, and `c & ~0x20` uppercases it.
- `'a' - 'A' == 32`.
- Bytes `>= 0x80` are not ASCII. In UTF-8 text they are parts of multi-byte
  sequences.

## SEE ALSO

utf-8(7), ctype.h(0p)
