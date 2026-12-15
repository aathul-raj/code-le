#ifndef JOIN_STRINGS_H
#define JOIN_STRINGS_H

#include <stddef.h>

/* malloc and free with a checker attached: the tests can make mem_alloc fail,
   and mem_free reports writes past the end of a block. Use these instead of
   malloc and free. */
void *mem_alloc(size_t size);
void  mem_free(void *p);

char *str_dup(const char *s);
char *str_join(const char *const *parts, size_t n, const char *sep);
char *str_repeat(const char *s, size_t times);

#endif
