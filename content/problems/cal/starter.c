#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    int month, year;

    if (argc != 3)
        return 0;
    month = atoi(argv[1]);
    year = atoi(argv[2]);
    /* validate, then print title, header, weeks */
    (void)month; (void)year;
    return 0;
}
