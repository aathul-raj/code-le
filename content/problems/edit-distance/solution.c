#include <stddef.h>
#include <string.h>

/* Single-row Wagner-Fischer. row[j] holds D(i, j) for the current i, where
   D(i, j) is the distance between the first i bytes of the long string and
   the first j bytes of the short one. Updating row[j] in place destroys
   D(i-1, j-1), which the next column still needs, so it is carried in diag. */
size_t edit_distance(const char *a, const char *b, size_t *work, size_t nwork)
{
    size_t m = strlen(a), n = strlen(b), i, j;
    const unsigned char *lng = (const unsigned char *)a, *sht = (const unsigned char *)b;

    if (n > m) { /* index the row by the shorter string */
        size_t t = m; m = n; n = t;
        lng = (const unsigned char *)b;
        sht = (const unsigned char *)a;
    }
    (void)nwork; /* guaranteed >= n + 1 */

    for (j = 0; j <= n; j++)
        work[j] = j; /* D(0, j): insert j bytes */
    for (i = 1; i <= m; i++) {
        size_t diag = work[0]; /* D(i-1, 0) */
        work[0] = i;           /* D(i, 0): delete i bytes */
        for (j = 1; j <= n; j++) {
            size_t up = work[j];  /* D(i-1, j) */
            size_t best = diag + (lng[i - 1] != sht[j - 1]);
            if (up + 1 < best) best = up + 1;                 /* delete */
            if (work[j - 1] + 1 < best) best = work[j - 1] + 1; /* insert */
            diag = up;
            work[j] = best;
        }
    }
    return work[n];
}
