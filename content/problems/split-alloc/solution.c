#include <string.h>
#include "problem.h"

static char *dup_n(const char *s, size_t n)
{
    char *r = mem_alloc(n + 1);
    if (r == NULL)
        return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

int strlist_split(struct strlist *out, const char *s, char sep)
{
    size_t count = 1, i = 0;
    char **items;
    const char *p;

    for (p = s; *p; p++)
        if (*p == sep)
            count++;
    items = mem_alloc((count + 1) * sizeof *items);
    if (items == NULL)
        return -1;
    for (p = s; i < count; i++) {
        const char *end = strchr(p, sep);
        size_t len = end ? (size_t)(end - p) : strlen(p);
        items[i] = dup_n(p, len);
        if (items[i] == NULL)
            goto fail;
        p += len + 1;              /* past the separator (unused after the last) */
    }
    items[count] = NULL;
    out->count = count;            /* publish only when nothing else can fail */
    out->items = items;
    return 0;

fail:
    while (i > 0)
        mem_free(items[--i]);
    mem_free(items);
    return -1;
}

int strlist_append(struct strlist *l, const char *s)
{
    char *copy = NULL, **items = NULL;
    size_t i;

    copy = dup_n(s, strlen(s));
    if (copy == NULL)
        goto fail;
    items = mem_alloc((l->count + 2) * sizeof *items);
    if (items == NULL)
        goto fail;
    for (i = 0; i < l->count; i++)
        items[i] = l->items[i];
    items[l->count] = copy;
    items[l->count + 1] = NULL;
    mem_free(l->items);            /* the old array only, not the strings */
    l->items = items;
    l->count++;
    return 0;

fail:
    mem_free(copy);
    mem_free(items);
    return -1;
}

void strlist_free(struct strlist *l)
{
    size_t i;
    for (i = 0; i < l->count; i++)
        mem_free(l->items[i]);
    mem_free(l->items);
    l->count = 0;
    l->items = NULL;
}
