#include <stddef.h>
#include <string.h>

static int is_delim(char c, const char *delims)
{
    /* Check for NUL first: strchr would find the terminator of delims. */
    return c != '\0' && strchr(delims, c) != NULL;
}

char *next_token(char **cursor, const char *delims)
{
    char *start = *cursor, *p;
    if (start == NULL)
        return NULL;
    p = start;
    while (*p != '\0' && !is_delim(*p, delims))
        p++;
    if (*p == '\0') {
        *cursor = NULL;          /* last token: nothing follows */
    } else {
        *p = '\0';
        *cursor = p + 1;
    }
    return start;
}

size_t split(char *s, const char *delims, char **fields, size_t max)
{
    size_t n = 0;
    char *cur = s;
    /* Split off at most max - 1 tokens; whatever remains is the last field. */
    while (cur != NULL && n + 1 < max)
        fields[n++] = next_token(&cur, delims);
    if (cur != NULL)
        fields[n++] = cur;
    return n;
}
