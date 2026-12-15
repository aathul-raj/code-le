#include <stdint.h>
#include <string.h>
#include "problem.h"

char *str_dup(const char *s)
{
    size_t len = strlen(s);
    char *r = mem_alloc(len + 1);       /* + 1 for the NUL */
    if (r == NULL)
        return NULL;
    memcpy(r, s, len + 1);
    return r;
}

char *str_join(const char *const *parts, size_t n, const char *sep)
{
    size_t seplen = strlen(sep), total = 0, off = 0;
    char *r;
    /* Measure first. Strings that exist in memory can't sum past SIZE_MAX here. */
    for (size_t i = 0; i < n; i++)
        total += strlen(parts[i]) + (i > 0 ? seplen : 0);
    r = mem_alloc(total + 1);
    if (r == NULL)
        return NULL;
    for (size_t i = 0; i < n; i++) {
        size_t len = strlen(parts[i]);
        if (i > 0) {
            memcpy(r + off, sep, seplen);
            off += seplen;
        }
        memcpy(r + off, parts[i], len);
        off += len;
    }
    r[off] = '\0';
    return r;
}

char *str_repeat(const char *s, size_t times)
{
    size_t len = strlen(s), off = 0;
    char *r;
    /* len * times + 1 must not wrap. */
    if (len != 0 && times > (SIZE_MAX - 1) / len)
        return NULL;
    r = mem_alloc(len * times + 1);
    if (r == NULL)
        return NULL;
    for (size_t i = 0; i < times; i++, off += len)
        memcpy(r + off, s, len);
    r[off] = '\0';
    return r;
}
