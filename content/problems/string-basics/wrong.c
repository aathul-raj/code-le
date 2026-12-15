/* my_strcpy stops at the NUL without copying it: dst is left unterminated. */
#include <stddef.h>

size_t my_strlen(const char s[])
{
    size_t n = 0;
    while (s[n] != '\0')
        n++;
    return n;
}

int my_strcmp(const char a[], const char b[])
{
    size_t i = 0;
    while (a[i] != '\0' && a[i] == b[i])
        i++;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

void my_strcpy(char dst[], const char src[])
{
    for (size_t i = 0; src[i] != '\0'; i++)
        dst[i] = src[i];
}

int last_index_of(const char s[], char c)
{
    int last = -1;
    for (int i = 0; s[i] != '\0'; i++)
        if (s[i] == c)
            last = i;
    return last;
}
