---
title: alignment(7)
summary: object alignment, power-of-two rounding and why addresses matter
---

## DESCRIPTION

Every object type has an **alignment requirement**: a power of two `A` such
that objects of that type must live at addresses that are multiples of `A`.
`_Alignof(T)` (C11, `<stdalign.h>` spells it `alignof`) gives it.

Typical values:

```
type            host x86-64 / arm64    wasm32
char            1                      1
short           2                      2
int, float      4                      4
long            8                      4
long long       8                      8
double          8                      8
void *          8                      4
max_align_t     16                     8 or 16
```

Accessing an object through a misaligned pointer is **undefined behaviour**.
On x86 it usually works (slowly); on other CPUs it traps, and optimisers
assume it never happens. UBSan reports it as "misaligned address".

`malloc` returns memory suitably aligned for any standard type
(`_Alignof(max_align_t)`). A buffer of `unsigned char` declared by you has
alignment 1: it can start at any address.

## POWER-OF-TWO ARITHMETIC

Alignment is always a power of two, which makes the arithmetic cheap. With
`A` a power of two and `x` an unsigned integer:

```
x is a power of two          x != 0 && (x & (x - 1)) == 0
x % A                        x & (A - 1)
x is a multiple of A         (x & (A - 1)) == 0
round x down to A            x & ~(A - 1)
round x up to A              (x + A - 1) & ~(A - 1)      may overflow near the top
padding up to next multiple  (0 - x) & (A - 1)           never overflows
```

`x & (x - 1)` clears the lowest set bit, so it is zero exactly when one bit
was set. `0 - x` on an unsigned type wraps modulo 2^N; its low bits are the
distance from `x` up to the next multiple of any power of two.

When `~(A - 1)` is computed, `A` must already have the width of `x`. If `A`
is a 32-bit `unsigned` and `x` is a 64-bit `uintptr_t`, `~(A - 1)` is
zero-extended and wipes out the high half of `x`.

## ALIGNING ADDRESSES

Alignment is a property of the **address**. To align a pointer, convert it
to `uintptr_t` (see pointers(7)), do the arithmetic, and step the original
pointer forward by the computed padding:

```c
uintptr_t addr = (uintptr_t)p;
size_t pad = (size_t)((0 - addr) & (uintptr_t)(A - 1));
p += pad;                     /* p is an unsigned char * */
```

Stepping the original pointer keeps it derived from its object, which is
what C's pointer rules expect. Converting an integer back to a pointer is
implementation-defined but works on all flat-memory targets.

## STRUCT PADDING

A struct's members are placed in order, each at an offset that is a multiple
of its alignment, and the struct's size is rounded up to a multiple of its
largest member alignment so that arrays of it stay aligned:

```c
struct s { char c; int i; char d; };   /* offsets 0, 4, 8; sizeof 12 */
```

## SEE ALSO

pointers(7), malloc(3), offsetof(3), stdint.h(0p)
