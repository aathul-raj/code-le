---
title: malloc(3)
summary: malloc, calloc, realloc, free and how each one fails
---

## SYNOPSIS

```c
#include <stdlib.h>

void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void  free(void *ptr);
```

## DESCRIPTION

**malloc()** allocates *size* bytes and returns a pointer to them. The memory
is not initialised. **calloc()** allocates an array of *nmemb* elements of
*size* bytes each and sets every byte to zero. It fails (returns NULL) if
`nmemb * size` would overflow, which a hand-written `malloc(n * size)` does
not check.

**realloc()** changes the size of the block at *ptr* to *size* bytes. The
contents are preserved up to the smaller of the old and new sizes; any added
bytes are uninitialised. The block may move: the returned pointer can differ
from *ptr*, in which case the old block has been freed. `realloc(NULL, n)`
behaves like `malloc(n)`.

**free()** releases a block obtained from these functions. `free(NULL)` does
nothing. Freeing anything else, or the same block twice, is undefined.

All returned pointers are aligned for any standard type
(`_Alignof(max_align_t)`).

## RETURN VALUE

On failure, **malloc()**, **calloc()** and **realloc()** return NULL.

**When realloc() fails, the original block is left untouched and still
allocated.** It is not freed and its contents are intact. The classic leak is
therefore:

```c
p = realloc(p, n);          /* on failure p becomes NULL: block leaked, data lost */
```

The safe pattern keeps the old pointer until the call succeeds:

```c
void *np = realloc(p, n);
if (np == NULL)
    return -1;              /* p is still valid */
p = np;
```

Size 0 is implementation-defined for all three: the result may be NULL or a
unique pointer that must still be freed. Avoid relying on either.

## OVERFLOW

Sizes are `size_t`, which wraps silently. Before computing `count * elem`,
check `count > SIZE_MAX / elem`. Before doubling a capacity, check
`cap > SIZE_MAX / 2 / elem`.

## SEE ALSO

alignment(7), pointers(7)
