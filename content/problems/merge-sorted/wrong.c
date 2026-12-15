/* Stops when either array runs out and only copies what's left of a. */
#include <stddef.h>

size_t merge(const int a[], size_t na, const int b[], size_t nb, int out[])
{
    size_t i = 0, j = 0, k = 0;
    while (i < na && j < nb) {
        if (b[j] < a[i])
            out[k++] = b[j++];
        else
            out[k++] = a[i++];
    }
    while (i < na)
        out[k++] = a[i++];
    return na + nb;
}

size_t unique(int a[], size_t n)
{
    size_t k, i;
    if (n == 0)
        return 0;
    k = 1;
    for (i = 1; i < n; i++)
        if (a[i] != a[k - 1])
            a[k++] = a[i];
    return k;
}
