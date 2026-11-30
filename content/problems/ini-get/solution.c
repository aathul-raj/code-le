#include <stddef.h>
#include <string.h>

static int is_ws(char c) { return c == ' ' || c == '\t'; }

/* Shrink [*b, *e) past spaces and tabs on both ends. */
static void trim(const char **b, const char **e)
{
    while (*b < *e && is_ws(**b)) (*b)++;
    while (*e > *b && is_ws((*e)[-1])) (*e)--;
}

/* Does the counted span [b, e) equal the C string s? */
static int span_eq(const char *b, const char *e, const char *s)
{
    size_t n = (size_t)(e - b);
    return strlen(s) == n && memcmp(b, s, n) == 0;
}

int ini_get(const char *text, const char *section, const char *key,
            char *out, size_t cap)
{
    const char *p = text, *vb = NULL, *ve = NULL;
    int in_sec = section[0] == '\0';    /* top of file is section "" */

    while (*p) {
        const char *b = p, *e = strchr(p, '\n'), *eq;
        if (!e) e = p + strlen(p);
        p = *e ? e + 1 : e;
        if (e > b && e[-1] == '\r') e--;
        trim(&b, &e);

        if (b == e || *b == ';' || *b == '#')
            continue;
        if (*b == '[' && e[-1] == ']' && e - b >= 2) {
            const char *nb = b + 1, *ne = e - 1;
            trim(&nb, &ne);
            in_sec = span_eq(nb, ne, section);
            continue;
        }
        if (!in_sec)
            continue;
        eq = memchr(b, '=', (size_t)(e - b));
        if (eq) {
            const char *kb = b, *ke = eq, *vb2 = eq + 1, *ve2 = e;
            trim(&kb, &ke);
            trim(&vb2, &ve2);
            if (kb != ke && span_eq(kb, ke, key)) {
                vb = vb2;               /* remember; a later one may win */
                ve = ve2;
            }
        }
    }
    if (!vb)
        return -1;
    if ((size_t)(ve - vb) + 1 > cap)
        return -2;
    memcpy(out, vb, (size_t)(ve - vb));
    out[ve - vb] = '\0';
    return (int)(ve - vb);
}
