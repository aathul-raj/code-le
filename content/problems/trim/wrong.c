/* reverse_range treats end as the last element, not one past it, so it also
   swaps in the byte at end. */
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
        return start;
    end = start;
    while (*end != '\0')
        end++;
    while (is_ws(end[-1]))
        end--;
    *end = '\0';
    return start;
}

void reverse_range(char *begin, char *end)
{
    while (begin < end) {
        char t = *begin;
        *begin = *end;
        *end = t;
        begin++;
        end--;
    }
}

void reverse_words(char *s)
{
    char *end = s, *p;
    while (*end != '\0')
        end++;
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
