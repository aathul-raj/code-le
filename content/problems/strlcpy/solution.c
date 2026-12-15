#include <stddef.h>
#include <string.h>

size_t my_strlcpy(char *dst, const char *src, size_t size)
{
    size_t len = strlen(src);
    if (size > 0) {
        size_t n = len < size - 1 ? len : size - 1;   /* size - 1 only when size > 0 */
        memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return len;
}

size_t my_strlcat(char *dst, const char *src, size_t size)
{
    size_t dlen = 0;
    /* Look for the terminator only inside the buffer. */
    while (dlen < size && dst[dlen] != '\0')
        dlen++;
    if (dlen == size)
        return size + strlen(src);     /* full and unterminated: write nothing */
    return dlen + my_strlcpy(dst + dlen, src, size - dlen);
}

size_t join_path(char *dst, size_t size, const char *dir, const char *file)
{
    size_t dlen = strlen(dir);
    int slash = dlen > 0 && dir[dlen - 1] != '/';
    my_strlcpy(dst, dir, size);
    if (slash)
        my_strlcat(dst, "/", size);
    my_strlcat(dst, file, size);
    /* Once dst is truncated, my_strlcat's return counts from the truncated
       string, so compute the full length directly. */
    return dlen + (size_t)slash + strlen(file);
}
