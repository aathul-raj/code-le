### Arrays that grow

A C array's size is fixed when it's created. To hold a number of elements
you don't know in advance, keep them in a heap block and track two numbers:

```
             len = 3 (elements in use)
            v
data ->  [ 10 | 20 | 30 | ?? | ?? | ?? ]
                            cap = 6 (elements the block can hold)
```

Appending stores into `data[len]` and increments `len`. When `len == cap`,
the block is full: get a bigger one, copy the elements over, free the old
one. **`realloc`** does all three steps:

```c
void *realloc(void *p, size_t size);
```

It returns a block of *size* bytes whose start holds the old contents (up to
the smaller of the two sizes). The block may be at a **new address**, in
which case the old one has been freed, so any pointer into the old block is
now dangling. `realloc(NULL, size)` is the same as `malloc(size)`.

### realloc's failure contract

When `realloc` fails it returns NULL and **does nothing else**: the old block
is still allocated, unchanged, and still yours. So this common line is a bug:

```c
p = realloc(p, n);      /* on failure: p becomes NULL, the only pointer to
                           the old block is gone (leaked), and so is the data */
```

Keep the result in a temporary, and change your structure only once you know
it succeeded:

```c
int *np = realloc(p, n);
if (np == NULL)
    return -1;          /* p still valid; nothing changed */
p = np;
```

This is a general pattern called **commit at the end**. Do everything that
can fail first, into temporaries, then update the real state in steps that
can't fail. A failed call then leaves no trace.

### Grow geometrically

If every append grew the block by one element, *n* appends would copy
1 + 2 + ... + n ≈ n²/2 elements. **Doubling** the capacity means each element
is copied only about once per doubling it lives through. The total work for
*n* appends is under 2*n* copies, which is **amortised O(1)** per append.
(Growing by any constant factor above 1 works. Some libraries use 1.5.)

The byte count `new_cap * sizeof(int)` is a `size_t` multiplication that can
wrap. Check `new_cap <= SIZE_MAX / sizeof(int)` before multiplying.

### Worked example: a growable string builder

```c
struct sb { char *buf; size_t len, cap; };    /* start as {NULL, 0, 0} */

int sb_putc(struct sb *b, char c)
{
    if (b->len == b->cap) {
        size_t ncap = b->cap ? 2 * b->cap : 16;
        if (b->cap > SIZE_MAX / 2)
            return -1;                        /* doubling would wrap */
        char *nb = realloc(b->buf, ncap);     /* commit at the end */
        if (nb == NULL)
            return -1;
        b->buf = nb;
        b->cap = ncap;
    }
    b->buf[b->len++] = c;
    return 0;
}
```

### Shifting elements: memmove

Inserting at index *i* moves `data[i .. len-1]` up one place. Removing moves
`data[i+1 .. len-1]` down one. Source and destination overlap, so use
`memmove` (from `my_memmove`), not `memcpy`. Its size is in **bytes**:
`(len - i) * sizeof(int)`.

### Allocators passed in as values

This problem's vector doesn't call `realloc` directly. It calls the one in
the `Allocator` it was given, through a stored function pointer:

```c
int *nd = v->alloc->realloc_fn(v->alloc->ctx, v->data, nbytes);
```

`realloc_fn` is a struct member that holds a function's address, and you
call it like any function. Pass `ctx` along untouched: it's for the
allocator's own use. Function pointers get a full problem of their own
later. Here they let the tests make any allocation fail on purpose.
