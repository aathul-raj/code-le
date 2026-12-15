---
title: next_token
summary: split a string in place by advancing the caller's pointer, like strsep
kind: fn
introduces: [ptr-to-ptr, const]
reviews: [pointer-arith, strings, pointers]
rating: 1200
minutes: 25
refs: [pointers, string.h]
reading:
  - { title: "man 3 strsep", url: "https://man7.org/linux/man-pages/man3/strsep.3.html" }
  - { title: "cdecl: translate C declarations to English", url: "https://cdecl.org/" }
takeaway: "To let a function move the caller's pointer, pass the pointer's address (a char **); and read const from right to left: const char * is a pointer you may move to chars you may not change."
---

## SYNOPSIS

```c
#include <stddef.h>

char  *next_token(char **cursor, const char *delims);
size_t split(char *s, const char *delims, char **fields, size_t max);
```

## DESCRIPTION

**next_token()** works like **strsep**(3). *\*cursor* points into a writable
string, or is NULL when there is nothing left. *delims* is a string of
delimiter characters, any one of which ends a token.

- If *\*cursor* is NULL, return NULL and do nothing else.
- Otherwise the token starts at *\*cursor*. Find the first character from
  there on that appears in *delims*. If there is one, overwrite it with
  `'\0'` and set *\*cursor* to the character just after it. If there is none,
  the token runs to the end of the string, and *\*cursor* becomes NULL.
- Return a pointer to the start of the token.

Two delimiters in a row produce an **empty token**. A delimiter at the very
end produces a final empty token. An empty string is one empty token. If
*delims* is empty, the whole string is one token.

**split()** breaks the writable string *s* into at most *max* fields
(*max* ≥ 1) and stores pointers to them in `fields[0]`, `fields[1]`, and so
on. It splits at the first `max - 1` delimiters and no more: if the string has
more fields than that, the **last stored field is the unsplit remainder**,
delimiters and all. Returns the number of fields stored.

## RETURN VALUE

**next_token()** returns the token, or NULL once *\*cursor* is NULL.
**split()** returns a count from 1 to *max*.

## EXAMPLES

```
char line[] = "a,b,,c";
char *cur = line;
next_token(&cur, ",")   -> "a"      cur points at "b,,c"
next_token(&cur, ",")   -> "b"      cur points at ",c"
next_token(&cur, ",")   -> ""       cur points at "c"
next_token(&cur, ",")   -> "c"      cur == NULL
next_token(&cur, ",")   -> NULL

char path[] = "usr/local/bin";
split(path, "/", f, 8)  -> 3        f = {"usr", "local", "bin"}

char kv[] = "key=a=b=c";
split(kv, "=", f, 2)    -> 2        f = {"key", "a=b=c"}
```

## CONSTRAINTS

- No `<string.h>` tokenizers (`strtok`, `strsep`). `strchr` is allowed.
- No allocation. Tokens point into the original string.
