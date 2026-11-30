#ifndef INTERN_H
#define INTERN_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char **slots;  /* cap entries, NULL = empty; owned (calloc/free) */
    size_t cap;          /* a power of two */
    size_t count;        /* strings stored */
    char *pool;          /* caller's byte arena that holds the copies */
    size_t pool_cap;
    size_t pool_used;
} InternTable;

uint32_t    fnv1a(const char *s);
int         intern_init(InternTable *t, char *pool, size_t pool_cap);
const char *intern(InternTable *t, const char *s);
const char *intern_lookup(const InternTable *t, const char *s);
void        intern_free(InternTable *t);

#endif
