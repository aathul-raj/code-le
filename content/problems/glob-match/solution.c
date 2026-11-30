#include <stddef.h>

/* Try to match one class at p against c. Returns a pointer just past the
   class's closing ']' and sets *ok, or NULL if the class is unterminated. */
static const char *class_match(const char *p, unsigned char c, int *ok)
{
    int neg = 0, hit = 0;
    const char *q = p + 1;              /* skip '[' */

    if (*q == '!') { neg = 1; q++; }
    if (*q == ']') {                    /* leading ']' is a member */
        hit |= c == ']';
        q++;
    }
    while (*q && *q != ']') {
        unsigned char lo = (unsigned char)*q;
        if (q[1] == '-' && q[2] && q[2] != ']') {
            unsigned char hi = (unsigned char)q[2];
            hit |= lo <= c && c <= hi;
            q += 3;
        } else {
            hit |= lo == c;
            q++;
        }
    }
    if (!*q)
        return NULL;
    *ok = hit != neg;
    return q + 1;
}

/* Iterative matcher with single-star backtracking. When a later star is
   seen, the earlier one never needs revisiting: whatever the later star
   can't absorb, no different split of the earlier star would help. So we
   keep only the most recent star, giving O(|pat| * |str|) worst case. */
int glob_match(const char *pat, const char *str)
{
    const char *p = pat, *s = str;
    const char *star_p = NULL, *star_s = NULL;

    while (*s) {
        if (*p == '*') {
            while (*p == '*') p++;
            star_p = p;                 /* pattern after the star */
            star_s = s;                 /* star currently eats nothing */
            continue;
        }
        if (*p == '?') {
            p++; s++;
            continue;
        }
        if (*p == '[') {
            int ok = 0;
            const char *next = class_match(p, (unsigned char)*s, &ok);
            if (next && ok) { p = next; s++; continue; }
            if (!next && *s == '[') { p++; s++; continue; }   /* literal '[' */
        } else if (*p && *p == *s) {
            p++; s++;
            continue;
        }
        if (!star_p)
            return 0;
        /* mismatch: let the last star eat one more character and retry */
        p = star_p;
        s = ++star_s;
    }
    while (*p == '*')
        p++;
    return *p == '\0';
}
