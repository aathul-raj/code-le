---
title: reading-lines(7)
summary: reading lines of any length from stdin in portable C
---

## SYNOPSIS

```c
#include <stdio.h>
#include <stdlib.h>
char *fgets(char *buf, int n, FILE *f);
int getchar(void);
void *realloc(void *p, size_t n);
```

## DESCRIPTION

ISO C has no function that reads an entire line of unknown length.
`getline(3)` exists only on POSIX systems. The portable tools are `fgets`
and `getchar`.

### fgets

`fgets(buf, n, f)` reads until it has stored a `\n`, has stored `n - 1`
bytes, or hits end of file, then NUL-terminates. It returns *buf*, or
**NULL** if end of file came before any byte was read.

- The `\n`, if read, is **kept** in *buf*. Strip it with
  `buf[strcspn(buf, "\n")] = '\0';`.
- If a line is longer than `n - 1` bytes, `fgets` returns the first part
  **without** a `\n`, and the next call returns the continuation. A buffer
  that lacks a `\n` means either "line too long" or "last line had no
  newline". Check `feof` or read again to tell which.
- A NUL byte in the input is stored like any other byte, but `strlen` will
  stop at it.

`fgets` is fine when line length has a stated upper bound and the buffer is
larger than that bound.

### A growable line reader

For unbounded lines, read one byte at a time into a heap buffer that
doubles when full:

```c
/* Reads one line without its '\n'. *buf and *cap persist across calls.
   Returns the line length, or -1 at end of input. */
long read_line(char **buf, size_t *cap)
{
    size_t len = 0;
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (len + 1 >= *cap) {
            size_t ncap = *cap ? *cap * 2 : 128;
            char *p = realloc(*buf, ncap);
            if (!p) return -1;            /* or abort */
            *buf = p; *cap = ncap;
        }
        (*buf)[len++] = (char)c;
    }
    if (c == EOF && len == 0) return -1;
    if (*cap == 0) {                      /* empty line before any growth */
        char *p = realloc(*buf, 1);
        if (!p) return -1;
        *buf = p; *cap = 1;
    }
    (*buf)[len] = '\0';
    return (long)len;
}
```

Usage:

```c
char *line = NULL; size_t cap = 0; long n;
while ((n = read_line(&line, &cap)) >= 0) { /* line[0..n) */ }
free(line);
```

Doubling makes the total cost of all reallocations linear in the input
size. Reusing one buffer for every line means allocation only happens when a
line is longer than every earlier one.

### Line semantics

POSIX defines a line as bytes ending in `\n`. Most tools also accept a final
"incomplete line" with no `\n` and treat it like a complete one. With the
reader above, input `"a\nb"` yields `"a"` then `"b"`, and `"a\n"` yields only
`"a"`. There is no empty line after a trailing newline.

`getchar` returns `int` so it can represent every byte (`0..255`) plus
`EOF`. Keep its result in an `int`.

### Performance

`getchar` is a buffered call and is fast enough for megabytes of input.
Reading in `fread` chunks and scanning for `\n` with `memchr` is faster but
must handle lines that span chunk boundaries.

## SEE ALSO

stdio-binary(7), malloc(3)
