/* Bug: the row is always indexed by b, without checking which string is
   shorter. When b is the longer string the row needs strlen(b) + 1 slots and
   runs off the end of work. */
#include <stddef.h>
#include <string.h>

size_t edit_distance(const char *a, const char *b, size_t *work, size_t nwork)
{
    size_t m = strlen(a), n = strlen(b), i, j;
    (void)nwork;
    for (j = 0; j <= n; j++)
        work[j] = j;
    for (i = 1; i <= m; i++) {
        size_t diag = work[0];
        work[0] = i;
        for (j = 1; j <= n; j++) {
            size_t up = work[j];
            size_t best = diag + (a[i - 1] != b[j - 1]);
            if (up + 1 < best) best = up + 1;
            if (work[j - 1] + 1 < best) best = work[j - 1] + 1;
            diag = up;
            work[j] = best;
        }
    }
    return work[n];
}
