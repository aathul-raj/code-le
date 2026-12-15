---
title: my_strlen
summary: length, comparison, copying and searching, for strings that end in a NUL byte
kind: fn
introduces: [strings]
reviews: [arrays, loops]
rating: 900
minutes: 20
refs: [string.h, ascii]
reading:
  - { title: "Beej's Guide to C: strings", url: "https://beej.us/guide/bgc/html/split/strings.html" }
takeaway: "A C string is a char array whose end is marked by a 0 byte: every loop over a string stops at that byte, and every copy has to include it."
---

## SYNOPSIS

```c
#include <stddef.h>

size_t my_strlen(const char s[]);
int    my_strcmp(const char a[], const char b[]);
void   my_strcpy(char dst[], const char src[]);
int    last_index_of(const char s[], char c);
```

## DESCRIPTION

You'll write four of the most-used functions in C. The real ones live in
`<string.h>`, but here you write them yourself, so don't include that header.

**my_strlen()** returns the number of characters in *s* before its
terminating NUL byte.

**my_strcmp()** compares *a* and *b* character by character, as
**unsigned char** values (0 to 255), and returns a negative number if *a*
sorts before *b*, 0 if they are equal, and a positive number if *a* sorts
after *b*. At the first position where they differ, the string with the
smaller character there sorts first. If one string is a prefix of the other,
the shorter one sorts first. Only the sign of the result matters.

**my_strcpy()** copies the string *src*, **including its terminating NUL**,
into *dst*, which has room for at least `my_strlen(src) + 1` chars.

**last_index_of()** returns the index of the **last** occurrence of the
character *c* in *s*, or -1 if *c* does not occur. *c* is never `'\0'`.

## RETURN VALUE

As described.

## EXAMPLES

```
my_strlen("hello")            -> 5
my_strlen("")                 -> 0
my_strcmp("apple", "apply")   -> negative   ('e' < 'y')
my_strcmp("app", "apple")     -> negative   (prefix)
my_strcmp("same", "same")     -> 0
my_strcpy(buf, "hi")          -> buf holds 'h', 'i', '\0'
last_index_of("banana", 'a')  -> 5
last_index_of("banana", 'z')  -> -1
```

## CONSTRAINTS

- Don't include `<string.h>` or call its functions.
- Never read past a string's terminating NUL, and never write past
  `dst[my_strlen(src)]`.
