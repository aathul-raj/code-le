#include <stddef.h>
#include <string.h>

size_t my_strlcpy(char *dst, const char *src, size_t size)
{
    /* your code here */
    (void)dst; (void)size;
    return strlen(src);
}

size_t my_strlcat(char *dst, const char *src, size_t size)
{
    /* your code here */
    (void)dst; (void)size;
    return strlen(src);
}

size_t join_path(char *dst, size_t size, const char *dir, const char *file)
{
    /* your code here */
    (void)dst; (void)size; (void)dir; (void)file;
    return 0;
}
