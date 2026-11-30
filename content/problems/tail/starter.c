#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    long k = 10;

    if (argc == 3 && strcmp(argv[1], "-n") == 0)
        k = atol(argv[2]);
    /* keep the last k lines in a ring buffer, then print them in order */
    (void)k;
    return 0;
}
