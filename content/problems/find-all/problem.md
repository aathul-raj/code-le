---
title: find_all
summary: every occurrence of a pattern in linear time, the knuth-morris-pratt way
kind: fn
topics: [algorithms, strings]
difficulty: 3
minutes: 25
refs: [malloc, string.h]
---

## SYNOPSIS

```c
#include <stddef.h>

size_t find_all(const char *hay, const char *needle, size_t *out, size_t cap);
```

## DESCRIPTION

**find_all()** finds every offset `i` such that the NUL-terminated string
*needle* occurs in the NUL-terminated string *hay* starting at `hay[i]`,
that is `memcmp(hay + i, needle, strlen(needle)) == 0` with
`i + strlen(needle) <= strlen(hay)`.

Occurrences **may overlap**: `"aa"` occurs in `"aaaa"` at 0, 1 and 2.

The offsets are written to *out* in ascending order. At most *cap* offsets
are written; any beyond that are counted but not stored. *out* may be NULL
when *cap* is 0. Never write `out[cap]` or beyond.

An empty *needle* occurs at every offset from 0 to `strlen(hay)` inclusive,
so it has `strlen(hay) + 1` occurrences. (This agrees with **strstr()**,
which finds `""` at the start of any string, including `""` itself.)

## RETURN VALUE

The **total** number of occurrences, even when it exceeds *cap*.

## EXAMPLES

```
find_all("abababa", "aba", out, 8)   -> 3, out = {0, 2, 4}
find_all("aaaa", "aa", out, 8)       -> 3, out = {0, 1, 2}
find_all("aaaa", "aa", out, 1)       -> 3, out = {0}
find_all("abc", "abcd", out, 8)      -> 0
find_all("ab", "", out, 8)           -> 3, out = {0, 1, 2}
```

## CONSTRAINTS

- `strlen(hay) <= 2000000`, `strlen(needle) <= 100000`.
- Run in **O(strlen(hay) + strlen(needle))** time. Some hidden inputs are
  built so that comparing the needle afresh at every offset takes billions of
  steps and times out.
- You may **malloc()** O(strlen(needle)) memory, and must free it.
- Bytes are compared as raw bytes.
