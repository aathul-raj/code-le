#include <stddef.h>
#include <string.h>

typedef int (*cmp_fn)(const void *a, const void *b);

void isort(void *base, size_t n, size_t size, cmp_fn cmp)
{
    unsigned char *a = base, tmp[256];
    for (size_t i = 1; i < n; i++) {
        size_t j = i;
        /* Find the slot: move left only past strictly greater elements (stable). */
        while (j > 0 && cmp(a + (j - 1) * size, a + i * size) > 0)
            j--;
        if (j == i)
            continue;
        memcpy(tmp, a + i * size, size);
        memmove(a + (j + 1) * size, a + j * size, (i - j) * size);
        memcpy(a + j * size, tmp, size);
    }
}

void *bsearch_first(const void *key, const void *base, size_t n, size_t size, cmp_fn cmp)
{
    const unsigned char *a = base;
    size_t lo = 0, hi = n;
    /* Invariant: elements before lo are < key, elements from hi on are >= key. */
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cmp(key, a + mid * size) > 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo < n && cmp(key, a + lo * size) == 0)
        return (void *)(a + lo * size);
    return NULL;
}
