#include <stddef.h>

size_t b64_encode(const unsigned char *src, size_t n, char *dst)
{
    /* your code here */
    (void)src; (void)n;
    dst[0] = '\0';
    return 0;
}

ptrdiff_t b64_decode(const char *src, size_t len, unsigned char *dst)
{
    /* your code here */
    (void)src; (void)len; (void)dst;
    return -1;
}
