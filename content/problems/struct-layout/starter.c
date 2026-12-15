#include <stddef.h>

size_t layout(const char *fields, size_t *offsets, size_t *align)
{
    /* your code here */
    (void)fields; (void)offsets;
    *align = 1;
    return 0;
}

size_t min_size(const char *fields)
{
    /* your code here */
    (void)fields;
    return 0;
}
