### Buffers have sizes, and C never checks them

Every `char buf[N]` has room for N bytes, which means a string of at most
N - 1 characters plus its NUL. Writing past the end is undefined behaviour,
and historically the single largest source of security holes in C programs:
the classic exploit overflows a stack buffer to overwrite the function's
return address. `strcpy(buf, input)` and `gets` trust the input to fit. Never
write code like that.

### A good bounded-write contract

The careful libraries (BSD's `strlcpy`, and C's own `snprintf`) agree on
three rules:

1. **Take the buffer's total size** and never write beyond it.
2. **Always terminate** when the size is at least 1, so even a truncated
   result is a valid string.
3. **Return the length you wanted to produce.** The caller detects
   truncation with `ret >= size`, and can retry with a buffer of `ret + 1`
   bytes.

```c
char name[16];
if (snprintf(name, sizeof name, "user-%d", id) >= (int)sizeof name)
    /* truncated: handle it, don't ignore it */;
```

`strncpy` breaks rule 2: when the source doesn't fit, it leaves the
destination **unterminated**. (It also pads short copies with zeros.) It was
designed for fixed-width fields in old file formats, not for strings, which
is why the safer functions exist.

### The size_t trap

`size - 1` with `size == 0` is the largest `size_t`, so "copy up to
`size - 1` characters" turns into "copy everything" for the one size where
you should copy nothing. Handle `size == 0` **before** computing `size - 1`.

### Worked example: fill with a character

A related bounded writer: write *n* copies of *c*, as much as fits.

```c
size_t repeat_char(char *dst, size_t size, char c, size_t n)
{
    if (size > 0) {
        size_t k = n < size - 1 ? n : size - 1;   /* size - 1 is safe here */
        for (size_t i = 0; i < k; i++)
            dst[i] = c;
        dst[k] = '\0';
    }
    return n;                  /* the length it wanted, not what fit */
}
```

All three rules are there: `size == 0` writes nothing, a truncated result
still ends in a NUL, and the return value tells the caller how much room it
would have needed.

### Appending, and where the existing string ends

Appending needs the current length of the destination. Never search for the
NUL beyond the buffer's size: if the caller passes a buffer that isn't
terminated within its size, you would read past its end. Search only the
first *size* bytes, and treat "no NUL found" as its own case.

Repeated appends with `strcat` rescan the whole destination every time, so
building a long string piece by piece takes quadratic time ("Shlemiel the
painter"). Returning lengths, as these functions do, lets a caller keep track
of where the end is instead.
