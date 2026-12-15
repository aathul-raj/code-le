### Arrays of arrays

A two-dimensional array is an array whose elements are themselves arrays:

```c
char grid[3][4];      /* 3 rows, each an array of 4 chars */
grid[1][2] = '#';     /* row 1, column 2 */
```

In memory it is still one contiguous block. The rows are laid end to end,
which is called **row-major** order:

```
grid[0][0..3]   grid[1][0..3]   grid[2][0..3]
+--+--+--+--+  +--+--+--+--+  +--+--+--+--+
|  |  |  |  |  |  |  |# |  |  |  |  |  |  |
+--+--+--+--+  +--+--+--+--+  +--+--+--+--+
byte 0          byte 4          byte 8
```

Element `[y][x]` lives at position `y * 4 + x` in the block. That's why loops
over a grid usually put *y* (rows) outside and *x* (columns) inside: the inner
loop then walks memory in order, which is also the fastest way to do it.

When the size is known only at run time, declare the array at the **largest**
size the problem allows and use only the part you need:

```c
static char board[100][101];   /* up to 100 rows of up to 100 chars + NUL */
```

`static` inside a function, or a declaration outside any function, gives the
array one fixed place in memory for the whole run instead of a place on the
stack. Big arrays belong there.

### Reading numbers and words: scanf

`scanf` (from `<stdio.h>`) reads formatted input, the mirror image of
`printf`:

```c
int w, h;
if (scanf("%d %d", &w, &h) != 2) { /* input was malformed */ }
char row[101];
scanf("%100s", row);   /* skips whitespace, reads one word, adds the NUL */
```

The `&` passes the *location* of each variable so scanf can store into it.
Pointers explain this properly in the next stage; for now, put `&` before
every `int` variable you give scanf. A `char` array doesn't take an `&`. The
return value is the number of items successfully read. `%100s` stops after
100 characters, so a 101-byte array can't overflow.

### Neighbours that wrap around

On a grid that wraps (a torus), the neighbour to the left of column 0 is
column `w - 1`. You've seen why `(x - 1) % w` doesn't work for `x = 0`: C's
`%` gives -1. Since `x + dx` is never less than -1, adding *w* first is
enough: `(x + dx + w) % w` is always in `0 .. w-1`.

### Worked example: a blur that must not read its own output

Replace every cell of a row of numbers by the sum of itself and its two
neighbours (wrapping around):

```c
void blur(const int in[], int out[], int n)
{
    for (int i = 0; i < n; i++)
        out[i] = in[(i - 1 + n) % n] + in[i] + in[(i + 1) % n];
}
```

Why two arrays? If you wrote the results back into `in` as you went,
computing `out[2]` would read the **already updated** value of element 1. Any
rule where all cells change "at the same time" needs the old state to stay
untouched until every new value is computed. That is **double buffering**:
read from one buffer, write the other, then swap their roles. Swapping roles
can be as cheap as flipping an index, `cur = 1 - cur`, when the two buffers
are `grid[2][H][W]`.
