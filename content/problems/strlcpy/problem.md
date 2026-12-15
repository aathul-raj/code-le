---
title: strlcpy
summary: copy and append strings into fixed-size buffers, truncating safely and reporting what was needed
kind: fn
introduces: [bounded-buffers]
reviews: [strings, int-types, pointer-arith]
rating: 1600
minutes: 25
refs: [string.h]
reading:
  - { title: "man 3 strlcpy (OpenBSD)", url: "https://man.openbsd.org/strlcpy.3" }
  - { title: "Joel Spolsky: Back to Basics (Shlemiel the painter)", url: "https://www.joelonsoftware.com/2001/12/11/back-to-basics/" }
takeaway: "A function that writes into a caller's buffer takes its size, never writes past it, always terminates when size > 0, and returns the length it wanted, so the caller can detect truncation with ret >= size."
---

## SYNOPSIS

```c
#include <stddef.h>

size_t my_strlcpy(char *dst, const char *src, size_t size);
size_t my_strlcat(char *dst, const char *src, size_t size);
size_t join_path(char *dst, size_t size, const char *dir, const char *file);
```

## DESCRIPTION

These follow the BSD **strlcpy**(3) contract. *size* is the **total** size
of the buffer *dst* in bytes, including room for the NUL. A function never
writes to `dst[size]` or beyond, and when *size* is at least 1 it always
leaves *dst* NUL-terminated. Each returns the length of the string it
**tried to create**. If that is `>= size`, the result was truncated.

**my_strlcpy()** copies up to `size - 1` characters of *src* to *dst* and
terminates it. It returns `strlen(src)`. If *size* is 0, it writes nothing.

**my_strlcat()** appends *src* to the string already in *dst*. Let *dlen*
be the length of that string, counting only within the first *size* bytes:

- If there is no NUL in the first *size* bytes (so *dlen* would be *size* or
  more), the buffer is already full and unterminated. Write nothing, and
  return `size + strlen(src)`.
- Otherwise, append at most `size - dlen - 1` characters of *src*,
  terminate, and return `dlen + strlen(src)`.

**join_path()** builds `dir + "/" + file` in *dst*, with the same
truncation rules as **my_strlcpy()**, and returns the full length of the
path. Add the `/` only if *dir* is non-empty and doesn't already end in
`/`. *dir* and *file* never overlap *dst*.

## RETURN VALUE

The length of the full, untruncated result, as described.

## EXAMPLES

```
char b[8];
my_strlcpy(b, "hello", 8)          -> 5     b = "hello"
my_strlcpy(b, "hello world", 8)    -> 11    b = "hello w"   (11 >= 8: truncated)
my_strlcpy(b, "x", 0)              -> 1     b untouched

char c[8] = "ab";
my_strlcat(c, "cdefghij", 8)       -> 10    c = "abcdefg"

join_path(b, 8, "usr", "bin")      -> 7     b = "usr/bin"
join_path(b, 8, "usr/", "bin")     -> 7     b = "usr/bin"
join_path(b, 8, "", "bin")         -> 3     b = "bin"
join_path(b, 4, "usr", "bin")      -> 7     b = "usr"
```

## CONSTRAINTS

- Don't call `strncpy`, `strncat`, `snprintf` or the real `strlcpy`.
  `strlen` is fine.
- **my_strlcat()** must not read beyond `dst[size - 1]` while looking for the
  existing terminator.
