#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct line {
    char *s;
    size_t len, cap;
};

/* Reads one line (without its '\n') into l, growing the buffer as needed.
   Returns 0 at end of input when no bytes were read. */
static int read_line(struct line *l)
{
    int c;
    l->len = 0;
    while ((c = getchar()) != EOF && c != '\n') {
        if (l->len + 1 >= l->cap) {
            size_t ncap = l->cap ? l->cap * 2 : 128;
            char *ns = realloc(l->s, ncap);
            if (!ns) exit(1);
            l->s = ns;
            l->cap = ncap;
        }
        l->s[l->len++] = (char)c;
    }
    if (c == EOF && l->len == 0)
        return 0;           /* nothing after the last '\n' */
    if (!l->s) {            /* an empty first line: make sure s is valid */
        l->s = malloc(1);
        if (!l->s) exit(1);
        l->cap = 1;
    }
    l->s[l->len] = '\0';
    return 1;
}

int main(void)
{
    struct line a = { 0 }, b = { 0 }, *prev = &a, *cur = &b, *t;
    long long count = 0;

    while (read_line(cur)) {
        if (count && cur->len == prev->len && memcmp(cur->s, prev->s, cur->len) == 0) {
            count++;
            continue;
        }
        if (count)
            printf("%7lld %s\n", count, prev->s);
        count = 1;
        t = prev; prev = cur; cur = t;      /* swap buffers instead of copying */
    }
    if (count)
        printf("%7lld %s\n", count, prev->s);
    free(a.s);
    free(b.s);
    return 0;
}
