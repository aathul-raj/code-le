### An array name is a pointer to its first element

In almost every expression, an array **decays** into a pointer to its first
element. That's what happens when you pass an array to a function, and it's
why the function can't know the length.

```c
char s[] = "hello";
char *p = s;          /* same as &s[0] */
```

### Arithmetic on pointers counts elements

Adding an integer to a pointer moves it by that many **elements**, not bytes:

```c
int v[4] = {10, 20, 30, 40};
int *p = v;           /* points at v[0] */
p + 2                 /* points at v[2]: 2 * sizeof(int) = 8 bytes further */
*(p + 2)              /* 30 */
p[2]                  /* exactly the same thing: p[i] means *(p + i) */
p++;                  /* p now points at v[1] */
*p++                  /* reads *p, THEN advances p (postfix ++ binds first) */
```

Subtracting two pointers into the same array gives the distance between them
in elements, as a `ptrdiff_t` (a signed integer type from `<stddef.h>`). Two
pointers into the same array can also be compared with `<`, `<=`, `==` and so
on.

### Half-open ranges

The cleanest way to describe a piece of an array is with two pointers:
**begin**, at the first element, and **end**, **one past** the last element.
Written `[begin, end)`.

```
        begin                   end
          |                      |
          v                      v
+----+----+----+----+----+----+----+
| a  | b  | c  | d  | e  | f  | \0 |
+----+----+----+----+----+----+----+
          [b    c    d    e)          length = end - begin = 4
```

It's popular because everything falls out without `+1`s and `-1`s:

- the length is `end - begin`;
- the range is empty exactly when `begin == end`;
- splitting `[b, e)` at *m* gives `[b, m)` and `[m, e)`, which touch without
  overlapping.

C lets you **form** the one-past-the-end pointer, and compare and subtract
with it, but **never dereference** it. Forming any other pointer outside the
array, even `begin - 1` and even if you never read through it, is undefined
behaviour. So a loop that walks backwards should decrement *before* reading,
`while (end > begin) { --end; ... *end ... }`, rather than starting at
`end - 1` and stepping past *begin*.

### Worked example: find a character, and a pointer version of strlen

```c
size_t ptr_strlen(const char *s)
{
    const char *p = s;
    while (*p != '\0')
        p++;
    return (size_t)(p - s);    /* distance walked */
}

/* First c in [begin, end), or end if there is none. */
const char *find(const char *begin, const char *end, char c)
{
    for (const char *p = begin; p != end; p++)
        if (*p == c)
            return p;
    return end;                /* "not found" is the end of the range */
}
```

Returning *end* for "not found" is another half-open habit: the caller
compares the result with *end* and needs no special NULL case. And a pointer
into a string is itself a string. If *p* points at the `w` of
`"hello world"`, then `p` *is* `"world"`.

### Two pointers moving towards each other

Many in-place algorithms use one pointer at each end of a range, stepping
them towards each other until they meet. Think carefully about when to stop:
with an odd number of elements they land on the same element, and with an
even number they cross.
