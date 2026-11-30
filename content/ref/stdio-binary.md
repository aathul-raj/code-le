---
title: stdio-binary(7)
summary: reading and writing raw bytes with stdio
---

## SYNOPSIS

```c
#include <stdio.h>
size_t fread(void *buf, size_t size, size_t n, FILE *f);
size_t fwrite(const void *buf, size_t size, size_t n, FILE *f);
int getchar(void);         /* returns unsigned char as int, or EOF */
int feof(FILE *f);  int ferror(FILE *f);
```

## DESCRIPTION

`fread(buf, 1, n, stdin)` reads **up to** n bytes and returns how many it
actually read. A short count means end of file or an error. Bytes can be any
value, including `0x00`.

`getchar()` returns the next byte as a value in `0..255`, or **EOF** (-1) at
the end. Always store its result in an `int`, never a `char`, or a `0xff`
byte becomes indistinguishable from EOF.

```c
int c;
while ((c = getchar()) != EOF) { /* c is 0..255 */ }

unsigned char buf[4096];
size_t n;
while ((n = fread(buf, 1, sizeof buf, stdin)) > 0) { /* use buf[0..n) */ }
```

## PITFALLS

- `fgets` stops at newlines, and `strlen` stops at the first NUL. Neither is
  binary safe.
- `while (!feof(f))` loops run one extra time. Test the return value of the
  read call instead.
- Output is buffered. That's fine here, because stdout is flushed when `main`
  returns.

## SEE ALSO

printf(3), ascii(7)
