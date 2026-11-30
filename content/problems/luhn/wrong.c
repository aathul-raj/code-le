/* Bug: doubles every second digit counting from the LEFT. That agrees with
   the real rule only when the number of digits is even. */
#include <stdio.h>
#include <string.h>

static const char *check(const char *s)
{
    int sum = 0, ndigits = 0;

    for (; *s; s++) {
        if (*s == ' ' || *s == '-')
            continue;
        if (*s < '0' || *s > '9')
            return "malformed";
        {
            int d = *s - '0';
            if (ndigits % 2 == 0) {
                d *= 2;
                if (d > 9) d -= 9;
            }
            sum += d;
            ndigits++;
        }
    }
    if (ndigits < 2)
        return "malformed";
    return sum % 10 == 0 ? "valid" : "invalid";
}

int main(void)
{
    static char line[1100];

    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = '\0';
        puts(check(line));
    }
    return 0;
}
