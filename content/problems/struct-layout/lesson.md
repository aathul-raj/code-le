### Alignment

Processors read memory most efficiently, and on some machines *only*, when
a value of size *n* sits at an address that's a multiple of *n*. So each
type has an **alignment**: the number its addresses must be a multiple of.
`int` usually has alignment 4 and `double` usually has 8. `_Alignof(T)`
(or `alignof` with `<stdalign.h>`) tells you the value, and `malloc` always
returns memory aligned for any type.

### Padding

Inside a struct, the compiler keeps members in declaration order (that's
guaranteed), but puts each one at the next offset that's a multiple of its
alignment. The gaps are **padding**: wasted bytes with unspecified contents.

```c
struct rec {
    char   tag;     /* offset 0, size 1                         */
                    /* 7 bytes padding: 1 isn't a multiple of 8 */
    double x;       /* offset 8, size 8                         */
    short  n;       /* offset 16, size 2                        */
                    /* 6 bytes tail padding                     */
};                  /* sizeof 24, alignment 8                   */
```

Two rules give you every layout:

1. **Member offset**: round the current end up to the member's alignment.
2. **Struct size**: round the end of the last member up to the struct's
   alignment, which is the **largest** alignment of any member.

Rule 2 creates **tail padding**. It exists because of arrays: in
`struct rec v[2]`, `v[1]` starts `sizeof(struct rec)` bytes after `v[0]`, so
the size has to keep `v[1].x` aligned too. An array member like `char[3]` has
the alignment of its element type, and a size of count × element size.

Rounding *x* up to a multiple of *a*:

```c
size_t round_up(size_t x, size_t a)
{
    return (x + a - 1) / a * a;          /* round_up(9, 4) == 12, round_up(8, 4) == 8 */
}
```

When *a* is a power of two, which all alignments are, `(x + a - 1) & ~(a - 1)`
does the same with a mask.

### offsetof and sizeof: ask the compiler

`offsetof(struct rec, n)` (from `<stddef.h>`) is 16, and `sizeof(struct rec)`
is 24. Never hard-code offsets or add up member sizes yourself: let the
compiler tell you. Knowing the rules is what lets you **predict** them, and
design structs that don't waste memory.

### Reordering

The same three members declared largest-alignment first:

```c
struct rec2 {
    double x;       /* 0  */
    short  n;       /* 8  */
    char   tag;     /* 10 */
};                  /* end 11, rounded to 8: sizeof 16 */
```

The struct went from 24 to 16 bytes, a third less memory and cache traffic
for an array of a million of them. Sorting members by decreasing alignment
leaves **no** internal padding (every size is a multiple of its alignment,
and alignments are powers of two), so only tail padding remains. No order
can beat that, since the size must be at least the sum of the member sizes,
rounded up to the struct's alignment.

Compilers won't reorder members for you, because C promises declaration
order. Layout is part of an ABI: two programs that share a struct through a
file, a socket or a library must agree on it exactly, which is why the
byte-order problem built records by hand instead of copying structs.
`#pragma pack` removes padding, at the cost of slow or faulting misaligned
access: a tool for matching an external format, not for saving memory.
