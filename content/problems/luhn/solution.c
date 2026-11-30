#include <stdio.h>
#include <string.h>

static const char *check(const char *s)
{
    size_t i = strlen(s);
    int sum = 0, ndigits = 0;

    /* Walk right to left so "every second digit" is counted from the check digit. */
    while (i-- > 0) {
        char c = s[i];
        if (c == ' ' || c == '-')
            continue;
        if (c < '0' || c > '9')
            return "malformed";
        {
            int d = c - '0';
            if (ndigits % 2 == 1) {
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

    /* Lines are at most 1000 bytes, so each fgets reads a whole line. */
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = '\0';
        puts(check(line));
    }
    return 0;
}
