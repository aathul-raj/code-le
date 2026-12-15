#include <limits.h>
#include <stddef.h>

void swap(int *a, int *b)
{
    int t = *a;    /* a temporary works even when a == b */
    *a = *b;
    *b = t;
}

int divmod(int a, int b, int *q, int *r)
{
    int qq, rr;
    if (b == 0 || (a == INT_MIN && b == -1))
        return -1;
    qq = a / b;
    rr = a % b;
    if (rr != 0 && (rr < 0) != (b < 0)) {
        qq--;
        rr += b;
    }
    /* store only once everything is computed */
    if (q) *q = qq;
    if (r) *r = rr;
    return 0;
}

void minmax(const int *v, size_t n, int *min, int *max)
{
    int lo, hi;
    if (n == 0)
        return;
    lo = hi = v[0];     /* start from a real element, not from 0 */
    for (size_t i = 1; i < n; i++) {
        if (v[i] < lo) lo = v[i];
        if (v[i] > hi) hi = v[i];
    }
    if (min) *min = lo;
    if (max) *max = hi;
}
