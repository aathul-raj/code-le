### Every object is bytes

Under the types, memory is a row of bytes, and every object, whether an
`int`, a struct or an array, occupies `sizeof` of them. `sizeof(int)` is 4 on
this machine, `sizeof(struct point)` is at least the sum of its members, and
`sizeof` of an array is the size of all its elements.

```c
int x = 0x11223344;
```

```
address   1000  1001  1002  1003
         +-----+-----+-----+-----+
x        | 44  | 33  | 22  | 11  |     (this machine stores the low byte first)
         +-----+-----+-----+-----+
```

C lets you look at any object's bytes through a pointer to **unsigned char**.
This is the one pointer type that may legally point into an object of any
type and read or write it byte by byte:

```c
const unsigned char *b = (const unsigned char *)&x;
b[0]   /* 0x44 */
```

### void *: an address with no type

Functions such as `memcpy`, `memset` and `malloc` work on memory of any
type, so their pointers have type **`void *`**: "an address, type unknown".
Any object pointer converts to `void *` and back automatically. But a
`void *` has no element size, so you can't dereference it, index it or do
arithmetic on it. Inside such a function, the first thing you do is convert
it to `unsigned char *`:

```c
void zero_bytes(void *p, size_t n)
{
    unsigned char *b = p;        /* now each b[i] is one byte */
    for (size_t i = 0; i < n; i++)
        b[i] = 0;
}

struct point pt;
zero_bytes(&pt, sizeof pt);      /* works for any object */
```

### Copies that overlap

Copying bytes from *src* to *dst* front to back is fine when the regions are
separate. When they **overlap**, a forward copy can overwrite source bytes it
hasn't read yet. Worked example, a related task: shift the elements of an
array right by one position, to make room at the front.

```c
/* v has room for n + 1 ints: v[0..n-1] used, v[n] free */
void shift_right(int *v, size_t n)
{
    for (size_t i = n; i > 0; i--)   /* back to front! */
        v[i] = v[i - 1];
}
```

Front to back would copy `v[0]` into `v[1]`, then copy that same value into
`v[2]`, and so on: every element ends up equal to `v[0]`. Going back to front,
each element is read before anything overwrites it. Shifting **left**, to
close a gap, is the mirror image: there, front to back is the safe direction.

That is the whole difference between `memcpy`, which may assume the regions
don't overlap and is undefined if they do, and `memmove`, which must handle
overlap in either direction.

### Comparing addresses of unrelated objects

To decide which region comes first, you want `dst < src`. But `<` on pointers
is only defined when both point into **the same** array. A `memmove` may be
handed two unrelated objects, and then the comparison is undefined behaviour
(compilers really do optimise based on it). The portable way is to convert
both to **`uintptr_t`** (from `<stdint.h>`), an integer type big enough to
hold any address, and compare the integers. On every flat-memory machine the
integer is simply the address.

### Counting down with an unsigned index

`size_t` can't go negative, so `for (size_t i = n - 1; i >= 0; i--)` never
stops: after 0 comes the largest `size_t`. Count down so that the test
happens before the decrement, as in the `shift_right` loop above, or with
`while (n-- > 0)`, which tests *n* first and then decrements it.
