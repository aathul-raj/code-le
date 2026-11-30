/* Plausible bug: on a mismatch after a star, it resumes the string at the
   point of failure instead of one past where the star started, so it never
   retries overlapping alignments ("*aab" vs "aaab" fails). */
#include <stddef.h>

static const char *class_match(const char *p, unsigned char c, int *ok)
{
    int neg = 0, hit = 0;
    const char *q = p + 1;
    if (*q == '!') { neg = 1; q++; }
    if (*q == ']') { hit |= c == ']'; q++; }
    while (*q && *q != ']') {
        unsigned char lo = (unsigned char)*q;
        if (q[1] == '-' && q[2] && q[2] != ']') { hit |= lo <= c && c <= (unsigned char)q[2]; q += 3; }
        else { hit |= lo == c; q++; }
    }
    if (!*q) return NULL;
    *ok = hit != neg;
    return q + 1;
}

int glob_match(const char *pat, const char *str)
{
    const char *p = pat, *s = str, *star_p = NULL;
    while (*s) {
        if (*p == '*') { while (*p == '*') p++; star_p = p; continue; }
        if (*p == '?') { p++; s++; continue; }
        if (*p == '[') {
            int ok = 0;
            const char *next = class_match(p, (unsigned char)*s, &ok);
            if (next && ok) { p = next; s++; continue; }
            if (!next && *s == '[') { p++; s++; continue; }
        } else if (*p && *p == *s) { p++; s++; continue; }
        if (!star_p) return 0;
        if (p == star_p) s++;
        p = star_p;
    }
    while (*p == '*') p++;
    return *p == '\0';
}
