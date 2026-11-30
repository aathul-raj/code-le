---
title: string.h(0p)
summary: the str* and mem* functions, their exact semantics and pitfalls
---

## SYNOPSIS

```c
#include <string.h>

size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
int    strncmp(const char *a, const char *b, size_t n);
char  *strcpy(char *dst, const char *src);
char  *strncpy(char *dst, const char *src, size_t n);
char  *strcat(char *dst, const char *src);
char  *strchr(const char *s, int c);
char  *strrchr(const char *s, int c);
char  *strstr(const char *hay, const char *needle);
size_t strspn(const char *s, const char *accept);
size_t strcspn(const char *s, const char *reject);

void  *memcpy(void *dst, const void *src, size_t n);
void  *memmove(void *dst, const void *src, size_t n);
void  *memset(void *s, int c, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
void  *memchr(const void *s, int c, size_t n);
```

## STRING FUNCTIONS

A C string is a sequence of bytes ending at the first `'\0'`. The `str*`
functions stop at that NUL; they cannot handle data containing zero bytes.

**strlen()** counts bytes before the NUL. It is O(n), so calling it in a
loop condition (`for (i = 0; i < strlen(s); i++)`) is O(n^2).

**strcmp()** compares bytes as `unsigned char` and returns negative, zero or
positive, not necessarily -1/0/1. **strncmp()** compares at most *n*
bytes, stopping early at a NUL. Note that `strncmp(s, "key", n) == 0` with
`n = strlen(s)` is true for any prefix of `"key"`; compare lengths too if
you need equality.

**strcpy()** and **strcat()** do no bounds checking. **strncpy()** is not
a "safe strcpy": if *src* has *n* or more bytes, *dst* is **not**
NUL-terminated; if it is shorter, the rest of *dst* is zero-filled.

**strchr()** returns a pointer to the first *c* in *s*, or NULL. Searching
for `'\0'` finds the terminator. **strrchr()** finds the last one.
**strstr()** finds the first occurrence of a substring (an empty needle
matches at *hay*).

**strspn()** returns the length of the initial run of characters that are
all in *accept*; **strcspn()** the length of the initial run containing
none of *reject*. `s + strcspn(s, ",\n")` points at the first comma or
newline, or at the NUL.

## MEMORY FUNCTIONS

The `mem*` functions take an explicit length and ignore NULs, so they work
on arbitrary bytes and on substrings that aren't NUL-terminated.

**memcpy()** requires that the regions do not overlap; use **memmove()**
when they might (it behaves as if copying through a temporary buffer).
**memset()** fills with `(unsigned char)c`. **memcmp()** compares bytes as
`unsigned char`. **memchr()** searches only the first *n* bytes, which makes
it the right tool for searching inside a counted span `[b, e)`:

```c
const char *colon = memchr(b, ':', (size_t)(e - b));   /* NULL if absent */
```

Passing NULL to any of these is undefined behaviour, **even when n is 0**.

## COUNTED SPANS

When the input must not be modified (so you cannot write a NUL into it),
represent substrings as a pointer and a length, or a begin/end pair.
Equality with a C string then needs both checks:

```c
strlen(s) == len && memcmp(p, s, len) == 0
```

## SEE ALSO

ctype.h(0p), ascii(7)
