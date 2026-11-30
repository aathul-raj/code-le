/* Classic bug: the comparator subtracts. a->lo - b->lo overflows int when
   the endpoints are large with opposite signs, so qsort gets an inconsistent
   ordering and the "sorted" array is not sorted. */
#include <stdlib.h>
#include "problem.h"

static int by_lo(const void *pa, const void *pb)
{
    const struct interval *a = pa, *b = pb;
    return a->lo - b->lo;
}

size_t merge_intervals(struct interval *v, size_t n)
{
    size_t k = 0, i;

    if (n == 0)
        return 0;
    qsort(v, n, sizeof *v, by_lo);
    for (i = 1; i < n; i++) {
        if (v[i].lo <= v[k].hi) {
            if (v[i].hi > v[k].hi)
                v[k].hi = v[i].hi;
        } else {
            v[++k] = v[i];
        }
    }
    return k + 1;
}
