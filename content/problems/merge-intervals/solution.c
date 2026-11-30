#include <stdlib.h>
#include "problem.h"

/* Return <0, 0 or >0 without subtracting: a->lo - b->lo overflows when the
   endpoints have opposite signs and large magnitudes. */
static int by_lo(const void *pa, const void *pb)
{
    const struct interval *a = pa, *b = pb;
    if (a->lo != b->lo)
        return (a->lo > b->lo) - (a->lo < b->lo);
    return (a->hi > b->hi) - (a->hi < b->hi);
}

size_t merge_intervals(struct interval *v, size_t n)
{
    size_t k = 0, i;

    if (n == 0)
        return 0;
    qsort(v, n, sizeof *v, by_lo);
    for (i = 1; i < n; i++) {
        if (v[i].lo <= v[k].hi) {
            /* Overlap: extend, but never shrink (v[i] may sit inside v[k]). */
            if (v[i].hi > v[k].hi)
                v[k].hi = v[i].hi;
        } else {
            v[++k] = v[i];
        }
    }
    return k + 1;
}
