#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[1100];

    while (fgets(line, sizeof line, stdin)) {
        /* print valid, invalid or malformed */
    }
    return 0;
}
