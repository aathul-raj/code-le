### Every exit is a cleanup obligation

Any function that acquires more than one resource (memory, files, locks) has
to handle the case where step 3 fails after steps 1 and 2 have succeeded.
Returning right there leaks whatever 1 and 2 acquired. Duplicating the
cleanup at every failure point works for two steps, but it gets out of sync
as the function grows:

```c
a = malloc(...);
if (!a) return -1;
b = malloc(...);
if (!b) { free(a); return -1; }
c = malloc(...);
if (!c) { free(b); free(a); return -1; }   /* and so on, growing every time */
```

### One way out: goto cleanup

C has no destructors or `finally`, so systems code (the Linux kernel, Git,
SQLite, CPython) uses a single cleanup block at the end of the function,
reached with `goto` from every failure point:

1. Set every resource variable to NULL before the first thing that can fail.
2. On any failure, `goto` the cleanup label.
3. The cleanup code frees everything that isn't NULL. `free(NULL)` does
   nothing, so you can usually free unconditionally.
4. On success, either hand the resources to the caller (and set the local
   variables to NULL so cleanup won't free them) or fall through cleanup
   with a success code.

Worked example, a related task: copy a file.

```c
int copy_file(const char *src, const char *dst)
{
    int rc = -1;                 /* pessimistic until the very end */
    FILE *in = NULL, *out = NULL;
    char *buf = NULL;
    size_t n;

    in = fopen(src, "rb");
    if (in == NULL) goto done;
    out = fopen(dst, "wb");
    if (out == NULL) goto done;
    buf = malloc(65536);
    if (buf == NULL) goto done;

    while ((n = fread(buf, 1, 65536, in)) > 0)
        if (fwrite(buf, 1, n, out) != n) goto done;
    if (ferror(in)) goto done;
    rc = 0;

done:
    free(buf);
    if (out != NULL && fclose(out) != 0) rc = -1;   /* closing can fail too */
    if (in != NULL) fclose(in);
    return rc;
}
```

Every path, successful or not, runs exactly the same release code.
`goto` has a bad reputation for jumping *backwards* into tangled loops. Jumping
*forward* to a single cleanup label is the structured exception handling C
doesn't have.

### Unwinding a partly built collection

When you allocate *n* things in a loop and the *i*-th fails, things `0 .. i-1`
exist and must be freed:

```c
for (i = 0; i < n; i++) {
    parts[i] = malloc(sizes[i]);
    if (parts[i] == NULL) {
        while (i > 0)
            free(parts[--i]);          /* free 0 .. i-1, newest first */
        free(parts);
        return -1;
    }
}
```

Alternatively, zero the whole array first (`calloc`, or a loop of NULLs).
Then cleanup can free every slot, since the unfilled ones are NULL.

### Publish last

The caller's data structure should change only once nothing else can fail.
Build the new state in local variables, and copy it into the caller's struct
as the final step: `*out = local;`. If anything goes wrong before then, the
caller sees exactly what it had before, which is the **strong guarantee**:
the operation either happened completely or not at all. It's the same
"commit at the end" rule as with `realloc`, applied to a whole function.

### Testing every failure point

Error paths are the least-tested code in most programs, because allocation
almost never fails on a developer's machine. The fix is **fault injection**:
run the operation once with the 1st allocation failing, again with the 2nd
failing, and so on, checking for leaks each time. That is what these tests
do, which means each of your `goto`s will actually be taken.
