#include <stddef.h>

/* Size (and alignment) of one element for a type code. */
static size_t type_size(char c)
{
    switch (c) {
    case 'c': return 1;
    case 's': return 2;
    case 'i': case 'f': return 4;
    default:  return 8;       /* l, d, p */
    }
}

static size_t round_up(size_t x, size_t a)
{
    return (x + a - 1) / a * a;
}

/* Parses one member at *p: returns its element size, stores its total size, advances *p. */
static size_t next_field(const char **p, size_t *total)
{
    size_t elem = type_size(**p), n = 0;
    (*p)++;
    while (**p >= '0' && **p <= '9')
        n = n * 10 + (size_t)(*(*p)++ - '0');
    *total = elem * (n ? n : 1);
    return elem;
}

size_t layout(const char *fields, size_t *offsets, size_t *align)
{
    size_t end = 0, maxa = 1, k = 0;
    while (*fields) {
        size_t total, a = next_field(&fields, &total);
        end = round_up(end, a);
        offsets[k++] = end;
        end += total;
        if (a > maxa)
            maxa = a;
    }
    *align = maxa;
    return round_up(end, maxa);         /* tail padding keeps arrays aligned */
}

size_t min_size(const char *fields)
{
    /* Largest alignment first leaves no internal padding. */
    size_t sum = 0, maxa = 1;
    while (*fields) {
        size_t total, a = next_field(&fields, &total);
        sum += total;
        if (a > maxa)
            maxa = a;
    }
    return round_up(sum, maxa);
}
