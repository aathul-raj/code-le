---
title: printf(3)
summary: formatted output, the conversions you actually use
---

## SYNOPSIS

```c
#include <stdio.h>
int printf(const char *fmt, ...);
int fprintf(FILE *f, const char *fmt, ...);
int snprintf(char *buf, size_t n, const char *fmt, ...);
int putchar(int c);  int puts(const char *s);  int fputs(const char *s, FILE *f);
```

## CONVERSION SPEC

`%[flags][width][.precision][length]conv`

```
conv  d i      signed decimal          u     unsigned decimal
      x X      unsigned hex            o     unsigned octal
      c        character (int arg)     s     string
      f e g    double                  p     pointer
      %        a literal %
flags -        left-justify            0     pad with zeros
      +        always show sign        ' '   space for positive numbers
      #        alternate form (0x prefix, etc.)
width          minimum field width; * takes it from an int argument
.prec          ints: minimum digits;  %s: max chars;  %f: digits after point
length hh h    char, short             l     long
       ll      long long               z     size_t
       j       intmax_t                t     ptrdiff_t
```

## EXAMPLES

```
printf("%08lx", 26ul)    -> 0000001a
printf("%02x", 7)        -> 07
printf("%-5s|", "ab")    -> ab   |
printf("%5.1f", 3.14159) ->   3.1
printf("%.3s", "abcdef") -> abc
printf("%*d", 4, 7)      ->    7
printf("%zu", sizeof(int)) -> 4
```

## NOTES

- Arguments narrower than `int` are promoted. A `char` with value `0xe2` that
  is **signed** becomes `-30`, and `%02x` then prints `ffffffe2`. Store raw
  bytes as `unsigned char`.
- `puts(s)` appends `'\n'`. `fputs(s, stdout)` does not.
- `snprintf` returns the length the output *would* have had, which can be more
  than `n - 1` if it was truncated.

## SEE ALSO

ascii(7), stdio-binary(7)
