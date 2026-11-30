/* Bug: after a full match the automaton restarts from zero instead of from
   fail[m - 1], so overlapping occurrences are missed. */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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
            q = 0;
        }
    }
    free(fail);
    return count;
}
