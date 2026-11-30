#include <stddef.h>
#include <stdint.h>

static void reverse(int *a, size_t lo, size_t hi) /* reverses a[lo, hi) */
{
    while (lo + 1 < hi) {
        int t = a[lo];
        a[lo++] = a[--hi];
        a[hi] = t;
    }
}

void rotate(int *a, size_t n, int64_t k)
{
    int64_t m;
    size_t r;

    if (n == 0)
        return;
    /* C's % truncates toward zero, so m is in (-n, n). It never overflows:
       only INT64_MIN % -1 would, and n is positive. Fold negatives up. */
    m = k % (int64_t)n;
    if (m < 0)
        m += (int64_t)n;
    r = (size_t)m;

    /* Right rotation by r: reverse everything, then reverse the first r
       and the last n - r elements back into order. */
    reverse(a, 0, n);
    reverse(a, 0, r);
    reverse(a, r, n);
}
