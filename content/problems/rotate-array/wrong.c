/* Bug: handles negative k by negating it. -INT64_MIN overflows, so the
   shift amount comes out larger than n and the reversals run off the end. */
#include <stddef.h>
#include <stdint.h>

static void reverse(int *a, size_t lo, size_t hi)
{
    while (lo + 1 < hi) {
        int t = a[lo];
        a[lo++] = a[--hi];
        a[hi] = t;
    }
}

void rotate(int *a, size_t n, int64_t k)
{
    size_t r;

    if (n == 0)
        return;
    if (k >= 0)
        r = (size_t)(k % (int64_t)n);
    else
        r = n - (size_t)(-k % (int64_t)n);
    if (r == n)
        r = 0;
    reverse(a, 0, n);
    reverse(a, 0, r);
    reverse(a, r, n);
}
