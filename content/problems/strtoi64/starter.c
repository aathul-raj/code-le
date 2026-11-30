#include <stdint.h>
#include <stddef.h>

int64_t strtoi64(const char *s, char **endptr, int base, int *overflow)
{
    /* your code here */
    (void)base;
    if (endptr) *endptr = (char *)s;
    if (overflow) *overflow = 0;
    return -1;
}
