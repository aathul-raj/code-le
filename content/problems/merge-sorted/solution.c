#include <stddef.h>

size_t merge(const int a[], size_t na, const int b[], size_t nb, int out[])
{
    size_t i = 0, j = 0, k = 0;
    /* invariant: out[0..k-1] holds a[0..i-1] and b[0..j-1], sorted; k == i + j */
    while (i < na && j < nb) {
        if (b[j] < a[i])           /* strict: on a tie, a goes first */
            out[k++] = b[j++];
        else
            out[k++] = a[i++];
    }
    /* at most one of these loops runs */
    while (i < na)
        out[k++] = a[i++];
    while (j < nb)
        out[k++] = b[j++];
    return k;
}

size_t unique(int a[], size_t n)
{
    size_t k, i;
    if (n == 0)
        return 0;
    /* invariant: a[0..k-1] are the distinct values of a[0..i-1] */
    k = 1;
    for (i = 1; i < n; i++)
        if (a[i] != a[k - 1])
            a[k++] = a[i];
    return k;
}
