#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Knuth-Morris-Pratt. fail[k] is the length of the longest proper prefix of
   needle[0..k] that is also a suffix of it. When a mismatch (or a full match)
   happens after matching q bytes, the next candidate alignment keeps
   fail[q - 1] bytes already matched, so no hay byte is ever re-read. */
size_t find_all(const char *hay, const char *needle, size_t *out, size_t cap)
{
    size_t n = strlen(hay), m = strlen(needle), i, q, count = 0;
    size_t *fail;

    if (m == 0) {
        for (i = 0; i <= n; i++)
            if (i < cap) out[i] = i;
        return n + 1;
    }
    if (m > n)
        return 0;

    fail = malloc(m * sizeof *fail);
    if (!fail)
        return 0;
    fail[0] = 0;
    for (i = 1, q = 0; i < m; i++) {
        while (q > 0 && needle[i] != needle[q])
            q = fail[q - 1];
        if (needle[i] == needle[q])
            q++;
        fail[i] = q;
    }

    for (i = 0, q = 0; i < n; i++) {
        while (q > 0 && hay[i] != needle[q])
            q = fail[q - 1];
        if (hay[i] == needle[q])
            q++;
        if (q == m) {
            if (count < cap)
                out[count] = i + 1 - m;
            count++;
            q = fail[q - 1]; /* keep the overlap: the match may restart inside itself */
        }
    }
    free(fail);
    return count;
}
