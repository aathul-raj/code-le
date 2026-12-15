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
    /* Stop at the first difference, or at the end of both (if a[i] is NUL and
       equal to b[i], b ended too). */
    while (a[i] != '\0' && a[i] == b[i])
        i++;
    /* Compare as unsigned char so bytes >= 128 sort after ASCII. A NUL (0)
       sorts before everything, which makes prefixes come first. */
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

void my_strcpy(char dst[], const char src[])
{
    size_t i = 0;
    do {
        dst[i] = src[i];
    } while (src[i++] != '\0');    /* the NUL is copied before the test ends the loop */
}

int last_index_of(const char s[], char c)
{
    int last = -1;
    for (int i = 0; s[i] != '\0'; i++)
        if (s[i] == c)
            last = i;
    return last;
}
