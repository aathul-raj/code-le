---
title: ctype.h(0p)
summary: character classification and case mapping
---

## SYNOPSIS

```c
#include <ctype.h>
int isspace(int c);  int isdigit(int c);  int isxdigit(int c);
int isalpha(int c);  int isalnum(int c);  int isupper(int c);
int islower(int c);  int isprint(int c);  int isgraph(int c);
int iscntrl(int c);  int ispunct(int c);
int tolower(int c);  int toupper(int c);
```

## DESCRIPTION

Each `is*` function returns nonzero if *c* belongs to the class and `0`
otherwise. The result is only "nonzero", not necessarily `1`, so test it for
truth rather than comparing it with `1`.

In the default **C locale** the classes are exactly:

```
isspace   ' ' \t \n \v \f \r          (0x20, 0x09-0x0d)
isdigit   0-9                         (0x30-0x39)
isxdigit  0-9 A-F a-f
isalpha   A-Z a-z
isalnum   isalpha || isdigit
isupper   A-Z          islower   a-z
iscntrl   0x00-0x1f and 0x7f
isprint   0x20-0x7e   (space through ~)
isgraph   0x21-0x7e   (isprint without space)
ispunct   isgraph && !isalnum
```

No byte `>= 0x80` is in any class in the C locale. Other locales may add
some, which is why programs that need a fixed byte set often test ranges
explicitly instead.

`tolower(c)` returns the lowercase letter if *c* is `A`-`Z`, otherwise *c*
unchanged. `toupper` is the mirror image.

## THE ARGUMENT RULE

*c* must be **EOF** or a value representable as `unsigned char` (`0..255`).
Anything else is undefined behaviour. On platforms where plain `char` is
signed, a byte such as `0xe9` stored in a `char` is negative, so

```c
char *s = ...;
isspace(s[i]);                  /* WRONG: UB for bytes >= 0x80 */
isspace((unsigned char)s[i]);   /* right */
```

The value returned by `getchar()` is already `0..255` or `EOF`, so it can be
passed directly.

## SEE ALSO

ascii(7), stdio-binary(7)
