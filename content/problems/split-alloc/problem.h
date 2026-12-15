#ifndef SPLIT_ALLOC_H
#define SPLIT_ALLOC_H

#include <stddef.h>

/* malloc and free with a checker attached: the tests can make any mem_alloc
   call fail, and they track every live block. Use these, not malloc/free. */
void *mem_alloc(size_t size);
void  mem_free(void *p);

struct strlist {
    size_t count;   /* number of strings */
    char **items;   /* items[0 .. count-1], then a NULL; or NULL when empty */
};

int  strlist_split(struct strlist *out, const char *s, char sep);
int  strlist_append(struct strlist *l, const char *s);
void strlist_free(struct strlist *l);

#endif
