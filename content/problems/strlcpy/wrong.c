/* Computes size - 1 before checking for size == 0, so a zero-sized buffer
   becomes a SIZE_MAX-sized one. */
#include <stddef.h>
#include <string.h>

size_t my_strlcpy(char *dst, const char *src, size_t size)
{
    size_t len = strlen(src);
    size_t n = len < size - 1 ? len : size - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
    return len;
}

size_t my_strlcat(char *dst, const char *src, size_t size)
{
    size_t dlen = 0;
    while (dlen < size && dst[dlen] != '\0')
        dlen++;
    if (dlen == size)
        return size + strlen(src);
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
    return dlen + (size_t)slash + strlen(file);
}
