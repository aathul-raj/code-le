### Values side by side

An **array** is a fixed number of values of one type, stored next to each
other in memory:

```c
int temps[5] = {12, 15, 9, 22, 17};
```

```
index      0     1     2     3     4
         +-----+-----+-----+-----+-----+
temps    | 12  | 15  |  9  | 22  | 17  |     5 ints, 20 bytes, contiguous
         +-----+-----+-----+-----+-----+
```

`temps[i]` is element *i*, counting from **0**, so the valid indices are
`0 .. 4` and `temps[5]` doesn't exist. You can read and assign elements like
ordinary variables: `temps[2] = 10;`.

### C does not check indices

Reading or writing `temps[5]`, or `temps[-1]`, is **undefined behaviour**.
There is no error message. The program touches whatever memory happens to
sit there: another variable, a return address, nothing at all. It might
crash, or carry on with corrupted data, or appear to work until next week.
Keeping every index in range is **your** job, and it is the most important
habit in C.

### Arrays as parameters carry no length

A function that takes an array is written like this:

```c
int sum(const int v[], size_t n)
```

The function doesn't receive a copy of the array. It receives the location of
the first element, and it has **no way to find out how many elements there
are**. That's why the length always travels as a separate parameter. (The
`[]` is really a pointer in disguise: `const int *v` means exactly the same
thing. Pointers get their own stage soon.) `const` promises that the function
only reads the elements. The compiler rejects any assignment to them.

`size_t` (from `<stddef.h>`) is the standard type for sizes, counts and
indices. It is an **unsigned** integer, which means it can never be negative.
Print it with `%zu`.

### Worked example: filter into another array

Copy only the even values of *v* to *out*, and return how many were copied.

```c
size_t evens(const int v[], size_t n, int out[])
{
    size_t k = 0;                 /* next free slot in out */
    for (size_t i = 0; i < n; i++)
        if (v[i] % 2 == 0)
            out[k++] = v[i];      /* store, then advance k */
    return k;
}
```

Two indices move independently: *i* visits every input element, and *k*
advances only when something is written. `out[k++] = x` stores into `out[k]`
and then increments *k*. The invariant: `out[0 .. k-1]` holds exactly the
evens from `v[0 .. i-1]`, in order. Since `k <= i <= n`, *k* never runs past
the space the caller provided.

The same pattern works **in place**, with *out* being *v* itself. *k* never
gets ahead of *i*, so the code only ever writes to slots it has already
read.

### Comparing positions in two arrays

When two inputs are both sorted, you can walk them together with one index
each. At every step, compare the two current elements and act on the
smaller. Each step consumes one element from exactly one array, so the loop
runs `na + nb` times. When one array runs out, whatever is left of the other
still has to be handled: the loop condition decides when you stop comparing,
not when you're finished.
