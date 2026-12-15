#include <string.h>
#include "problem.h"

const char *status_name(int code)
{
    switch (code) {
#define X(name, num, reason) case num: return #name;
        HTTP_STATUS_TABLE(X)
#undef X
    default: return NULL;
    }
}

const char *status_reason(int code)
{
    switch (code) {
#define X(name, num, reason) case num: return reason;
        HTTP_STATUS_TABLE(X)
#undef X
    default: return "Unknown";
    }
}

int status_from_name(const char *name)
{
#define X(n, num, reason) if (strcmp(name, #n) == 0) return num;
    HTTP_STATUS_TABLE(X)
#undef X
    return -1;
}

size_t status_count(void)
{
#define X(name, num, reason) + 1
    return 0 HTTP_STATUS_TABLE(X);
#undef X
}

#define DEFINE_STACK(NAME, T)                                           \
    void stack_##NAME##_init(struct stack_##NAME *s)                    \
    {                                                                   \
        s->len = 0;                                                     \
    }                                                                   \
    int stack_##NAME##_push(struct stack_##NAME *s, T v)                \
    {                                                                   \
        if (s->len == STACK_CAP)                                        \
            return -1;                                                  \
        s->items[s->len++] = v;                                         \
        return 0;                                                       \
    }                                                                   \
    int stack_##NAME##_pop(struct stack_##NAME *s, T *out)              \
    {                                                                   \
        if (s->len == 0)                                                \
            return -1;                                                  \
        *out = s->items[--s->len];                                      \
        return 0;                                                       \
    }

DEFINE_STACK(int, int)
DEFINE_STACK(dbl, double)
DEFINE_STACK(str, const char *)
