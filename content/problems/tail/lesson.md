### Input you can't size in advance

`fgets(buf, sizeof buf, stdin)` reads at most one buffer's worth. A longer
line comes back in pieces, and code that treats each piece as a line
silently breaks on the first long input. Real tools assume nothing about
line length: a line can be 3 bytes or 3 GB. The pattern for unbounded input
is **read into storage that grows**, the dynamic array from the last
problem, but holding characters:

```c
/* Reads one line (without its '\n') into *buf, growing it as needed.
   Returns its length, or -1 at end of input with nothing read. */
long read_line(char **buf, size_t *cap)
{
    size_t len = 0;
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (len + 1 >= *cap) {                       /* room for c and a NUL */
            size_t ncap = *cap ? 2 * *cap : 64;
            char *nb = realloc(*buf, ncap);
            if (nb == NULL)
                return -1;                           /* real code: report it */
            *buf = nb;
            *cap = ncap;
        }
        (*buf)[len++] = (char)c;
    }
    if (c == EOF && len == 0)
        return -1;                       /* nothing left */
    (*buf)[len] = '\0';
    return (long)len;                    /* a last line without '\n' still counts */
}
```

The caller keeps `buf` and `cap` between calls, so the buffer is
**reused**: it grows to the longest line seen and then stops allocating.
(POSIX has a ready-made version, `getline`.)

### Keep only what you still need

Storing *all* of a huge input just to look at the end of it wastes memory
proportional to the input. Ask what you need at the end, and keep only that.
For "the last *K* items", that's a **ring buffer**: *K* slots, with item
number *i* (counting from 0) written into slot `i % K`, overwriting the
item from *K* positions earlier.

```
K = 3, items a b c d e:

after a b c:   [a][b][c]
after d:       [d][b][c]      d overwrote a
after e:       [d][e][c]      oldest is c, in slot 5 % 3 = 2
```

After *n* items, if `n > K`, the oldest surviving item is number `n - K`, in
slot `(n - K) % K`, which equals `n % K`. Read the *K* slots in order from
there, wrapping around. If `n <= K`, nothing has been overwritten, so read
slots `0 .. n-1`. And `% K` with `K == 0` divides by zero, which is undefined
behaviour: handle that case before it happens.

### Writing bytes, not strings

`fwrite(buf, 1, len, stdout)` writes exactly *len* bytes, whatever they are.
`printf("%s")` stops at the first NUL, and needs one to be there.
