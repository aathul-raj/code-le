#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct line {
    char *s;
    size_t len, cap;
};

/* Reads one line (without '\n') into l, reusing and growing its buffer.
   Returns 0 at end of input when no bytes were read, leaving l untouched:
   the slot may still hold a line that has to be printed. */
static int read_line(struct line *l)
{
    size_t len = 0;
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (len == l->cap) {
            size_t ncap = l->cap ? l->cap * 2 : 64;
            char *ns = realloc(l->s, ncap);
            if (!ns) exit(1);
            l->s = ns;
            l->cap = ncap;
        }
        l->s[len++] = (char)c;
    }
    if (c == EOF && len == 0)
        return 0;
    l->len = len;
    return 1;
}

int main(int argc, char **argv)
{
    size_t k = 10, count = 0, i, start, n;
    struct line *ring;

    if (argc == 3 && strcmp(argv[1], "-n") == 0)
        k = (size_t)strtoul(argv[2], NULL, 10);
    if (k == 0)
        return 0;               /* no slots: and count % k would divide by zero */

    ring = calloc(k, sizeof *ring);
    if (!ring) return 1;
    /* Line number `count` goes in slot count % k, overwriting the line k back. */
    while (read_line(&ring[count % k]))
        count++;

    /* The oldest kept line is in slot count % k once the ring has wrapped,
       and in slot 0 before that. */
    n = count < k ? count : k;
    start = count < k ? 0 : count % k;
    for (i = 0; i < n; i++) {
        struct line *l = &ring[(start + i) % k];
        if (l->len)     /* an empty line may have a NULL buffer */
            fwrite(l->s, 1, l->len, stdout);
        putchar('\n');
    }
    for (i = 0; i < k; i++)
        free(ring[i].s);
    free(ring);
    return 0;
}
