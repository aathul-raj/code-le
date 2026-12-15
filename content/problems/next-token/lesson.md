### A pointer is a variable too, so it has an address

A function that should change an `int` in the caller takes an `int *`. A
function that should change a **pointer** in the caller takes a pointer to
that pointer:

```c
char text[] = "abc";
char *p = text;       /* p points at 'a'      */
char **pp = &p;       /* pp points at p       */
```

```
pp ----> p ----> 'a' 'b' 'c' '\0'
```

- `*pp` is *p* itself. Assigning `*pp = text + 2` moves the caller's *p*.
- `**pp` is the char *p* points at.
- `(*pp)++` advances *p* by one. The parentheses matter, because `*pp++`
  would advance *pp* instead.

### Worked example: a scanner that consumes what it reads

A tiny parser reads a number from the front of a string and moves the
caller's position past it, so the next call continues where this one
stopped:

```c
/* Reads decimal digits at *pos, returns their value, and advances *pos. */
int read_number(const char **pos)
{
    const char *p = *pos;        /* work on a local copy... */
    int n = 0;
    while (*p >= '0' && *p <= '9')
        n = n * 10 + (*p++ - '0');
    *pos = p;                    /* ...and publish the new position at the end */
    return n;
}

const char *s = "12+345";
int a = read_number(&s);        /* a = 12, s now points at "+345" */
s++;                            /* skip '+' */
int b = read_number(&s);        /* b = 345, s points at "" */
```

Copying `*pos` into a local, working with that, and storing it back once is
easier to read than writing `(*pos)` everywhere. This "cursor" pattern is
how most hand-written parsers in C are structured.

### const: a promise, checked by the compiler

`const` makes something read-only. With pointers there are two different
things that could be read-only, the pointer or what it points at, and the
position of `const` says which. **Read the declaration from right to left:**

```c
const char *p;        /* p is a pointer to char that is const:
                         you can move p, but not change *p        */
char *const p;        /* p is a const pointer to char:
                         you can change *p, but not move p        */
const char *const p;  /* neither                                  */
```

`const char *` in a parameter list is a promise to the caller: "I will only
read your characters." It also lets the caller pass a string literal, which
must never be written to. You can always pass a `char *` where a
`const char *` is expected (adding a promise is fine). The other direction
needs a cast, and the cast is almost always a mistake.

In `read_number` above, the parameter is `const char **`: a pointer to a
pointer you may move, which points at chars you may not change. In this
problem the cursor is `char **` without the const, because the function
writes `'\0'` bytes into the string.

### Searching for one of several characters

`strchr(s, c)` (from `<string.h>`) returns a pointer to the first `c` in
`s`, or NULL. One subtlety: the terminating NUL counts as part of the
string, so `strchr(s, '\0')` returns a pointer to the terminator, not NULL.
Think about what that means if you ask whether the current character is one
of the delimiters, and the current character is the end of the string.
