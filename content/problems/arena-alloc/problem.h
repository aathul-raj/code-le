#ifndef ARENA_H
#define ARENA_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    unsigned char *base; /* start of the caller's buffer */
    size_t cap;          /* size of the buffer in bytes */
    size_t used;         /* bytes consumed from base, including padding */
} Arena;

typedef size_t ArenaMark;

void      arena_init(Arena *a, void *buf, size_t cap);
void     *arena_alloc(Arena *a, size_t size, size_t align);
void      arena_reset(Arena *a);
ArenaMark arena_mark(const Arena *a);
void      arena_release(Arena *a, ArenaMark m);

#endif
