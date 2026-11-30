---
title: pointers(7)
summary: pointer arithmetic, comparison, conversion to integers and aliasing rules
---

## DESCRIPTION

A pointer value designates an object (or one element of an array) or is
NULL. C's rules are stated in terms of objects, not raw addresses, and the
optimiser is allowed to rely on them.

## ARITHMETIC

`p + n` for `T *p` moves `n` elements, that is `n * sizeof(T)` bytes. The
result must stay within the same array, or point **one past its last
element**. Forming any other pointer is undefined, even if you never
dereference it. A one-past-the-end pointer may be compared and subtracted
but not dereferenced.

`p - q` is defined only when both point into (or one past) the same array.
The result has type `ptrdiff_t` and counts elements.

`void *` has no element size; standard C forbids arithmetic on it. Convert to
`unsigned char *` (or `char *`) to step by bytes.

## COMPARISON

`==` and `!=` work for any two pointers of compatible type, and against
NULL. `<`, `<=`, `>`, `>=` are defined **only between pointers into the same
array** (or struct). Comparing unrelated pointers with `<` is undefined.

To order arbitrary addresses, convert to `uintptr_t` and compare the
integers. The mapping is implementation-defined, but on every flat-memory
platform (x86, ARM, RISC-V, WebAssembly) it is the plain address, so the
comparison does what you expect.

## INTEGER CONVERSION

`<stdint.h>` provides `uintptr_t` and `intptr_t`: integer types able to hold
any `void *` and convert back to an equal pointer. Use them, never `long` or
`int`, for address arithmetic: `long` is 32 bits on wasm32 and Windows,
while pointers may be 64. `size_t` is the type of object sizes and indices;
it is not guaranteed to hold a pointer, though it does on common targets.

Print a pointer with `%p` and a `(void *)` cast.

## POINTER TO POINTER

A `T **pp` holds the address of a variable of type `T *`. Writing through
it, `*pp = x`, changes that variable. This lets a function update a
caller's pointer, or lets a loop hold "the place where the current pointer
is stored" rather than the pointer itself:

```c
void set_null(int **pp) { *pp = NULL; }

int *p = &x;
set_null(&p);          /* p is now NULL */
```

## ALIASING

Two lvalues **alias** when they refer to the same memory. The *strict
aliasing* rule says an object may be accessed only through its own type
(ignoring signedness and qualifiers), a struct or union containing it, or a
character type. Reading an `int` through a `float *` is undefined. Character
types (`char`, `unsigned char`) may alias anything, which is why byte-wise
copy loops use `unsigned char *`.

`restrict` on a parameter is a promise that the memory it reaches is not
accessed through any other pointer during the call. `memcpy` uses it;
`memmove` does not.

## SEE ALSO

alignment(7), offsetof(3), malloc(3), stdint.h(0p)
