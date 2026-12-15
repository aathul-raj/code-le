#include <stddef.h>
#include <string.h>

typedef int (*cmp_fn)(const void *a, const void *b);

void isort(void *base, size_t n, size_t size, cmp_fn cmp)
{
    /* your code here */
    (void)base; (void)n; (void)size; (void)cmp;
}

void *bsearch_first(const void *key, const void *base, size_t n, size_t size, cmp_fn cmp)
{
    /* your code here */
    (void)key; (void)base; (void)n; (void)size; (void)cmp;
    return NULL;
}
