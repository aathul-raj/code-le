#include <stddef.h>

static int is_ws(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

char *trim(char *s)
{
    char *start = s, *end;
    while (is_ws(*start))
        start++;
    if (*start == '\0')
        return start;           /* only whitespace: write nothing */
    end = start;
    while (*end != '\0')
        end++;                  /* [start, end) is the rest of the string */
    while (is_ws(end[-1]))      /* safe: there is a non-space at or after start */
        end--;
    *end = '\0';
    return start;
}

void reverse_range(char *begin, char *end)
{
    /* Stop when the pointers meet or cross. Decrement end before using it, so no
       pointer ever goes outside [begin, end]. */
    while (begin < end) {
        char t;
        end--;
        if (begin == end)
            break;
        t = *begin;
        *begin = *end;
        *end = t;
        begin++;
    }
}

void reverse_words(char *s)
{
    char *end = s, *p;
    while (*end != '\0')
        end++;
    /* Reverse everything, then put each word's letters back in order. */
    reverse_range(s, end);
    p = s;
    while (p != end) {
        char *w;
        if (*p == ' ') {
            p++;
            continue;
        }
        w = p;
        while (p != end && *p != ' ')
            p++;
        reverse_range(w, p);
    }
}
