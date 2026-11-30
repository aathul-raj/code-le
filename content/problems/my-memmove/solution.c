#include <stddef.h>
#include <stdint.h>

void *my_memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    /* Compare addresses as integers. `d < s` on unrelated objects is
       undefined in C; the uintptr_t comparison is implementation-defined
       and is the plain address order on every flat-memory target. */
    if ((uintptr_t)d <= (uintptr_t)s) {
        /* dst starts at or before src: a forward copy only ever overwrites
           source bytes it has already read. */
        while (n--)
            *d++ = *s++;
    } else {
        /* dst starts after src: copy from the end so the overlapping tail
           of src is read before it is overwritten. */
        while (n--)
            d[n] = s[n];
    }
    return dst;
}
