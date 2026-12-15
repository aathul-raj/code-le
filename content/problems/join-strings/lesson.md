### Three places memory lives

| storage | created | destroyed | examples |
|---|---|---|---|
| **automatic** (the stack) | when the block starts | when the block ends | locals, parameters |
| **static** | when the program starts | when the program exits | globals, `static` locals, string literals |
| **allocated** (the heap) | when you call `malloc` | **when you call `free`** | whatever you ask for |

A local variable disappears when its function returns. A pointer to it that
outlives the function is **dangling**: the memory now belongs to whatever is
called next. Returning one is a classic bug that often appears to work until
some unrelated change:

```c
char *bad_greeting(void)
{
    char buf[32] = "hello";
    return buf;                 /* dangling: buf dies right here */
}
```

When data has to outlive the function that creates it, and its size isn't
known until run time, it goes on the **heap**.

### malloc and free

```c
#include <stdlib.h>

int *v = malloc(n * sizeof *v);    /* room for n ints; contents are garbage */
if (v == NULL)
    return -1;                     /* allocation can fail: always check */
/* ... use v[0] .. v[n-1] ... */
free(v);                           /* give it back, exactly once */
v = NULL;                          /* optional: makes accidental reuse obvious */
```

- `malloc(size)` returns a `void *` to *size* uninitialised bytes, or NULL.
  `calloc(n, size)` zeroes the memory for you.
- `sizeof *v` is the size of whatever *v* points at, so the line stays right
  if *v*'s type changes.
- `free(p)` releases a block that `malloc` returned. `free(NULL)` does
  nothing. Freeing anything else, or freeing the same block twice, is
  undefined behaviour, and so is using a block after freeing it.
- Memory you never free is **leaked**. A long-running program that leaks a
  little on every request eventually runs out.

### Ownership

C doesn't track who is responsible for freeing a block, so **you** decide,
and write it down. The usual convention: a function that returns newly
allocated memory says so in its documentation, and the caller **owns** the
result and must free it. Every allocation should have exactly one owner at a
time.

### Size computations overflow too

`n * sizeof(int)` is computed in `size_t`, which wraps around. If *n* is huge,
the product wraps to a **small** number, malloc happily returns a small
block, and the code then writes *n* elements into it. Check before
multiplying:

```c
if (n > SIZE_MAX / sizeof(int)) return NULL;   /* n * sizeof(int) would wrap */
```

### Worked example: a new array of a range

```c
/* Returns a new array {lo, lo+1, ..., hi-1}, which the caller must free,
   or NULL. *len receives its length. Requires lo <= hi. */
int *range_new(int lo, int hi, size_t *len)
{
    size_t n = (size_t)((long long)hi - lo);   /* fits: at most 2^32 - 1 */
    if (n > SIZE_MAX / sizeof(int))
        return NULL;
    int *v = malloc(n ? n * sizeof(int) : 1);  /* malloc(0) may return NULL */
    if (v == NULL)
        return NULL;
    for (size_t i = 0; i < n; i++)
        v[i] = lo + (int)i;
    *len = n;
    return v;
}
```

For strings, the size is **length + 1**. Forgetting the 1 writes the NUL one
byte past the end of the block, which usually corrupts the allocator's own
bookkeeping and crashes much later, somewhere unrelated. To build a string
from pieces, add up the lengths first, allocate once, then copy each piece
to its offset (`memcpy` is the tool, since you already know every length).
