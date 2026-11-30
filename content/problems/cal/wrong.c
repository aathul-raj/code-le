/* Bug: the Julian leap rule (every 4th year). February 1900 and 2100 get a
   29th day. The day of week from Sakamoto is still right. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const names[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December",
};

static int is_leap(int y)
{
    return y % 4 == 0;
}

static int days_in(int m, int y)
{
    static const int len[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2 && is_leap(y) ? 29 : len[m - 1];
}

/* Sakamoto's method: 0 = Sunday. Treating Jan and Feb as months of the
   previous year puts the leap day at the end, so the y/4 - y/100 + y/400
   term counts exactly the leap days before the date. */
static int day_of_week(int y, int m, int d)
{
    static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

int main(int argc, char **argv)
{
    char title[32];
    int month, year, first, n, d, col;

    if (argc != 3)
        return 0;
    month = atoi(argv[1]);
    year = atoi(argv[2]);
    if (month < 1 || month > 12 || year < 1 || year > 9999) {
        puts("cal: invalid date");
        return 0;
    }

    snprintf(title, sizeof title, "%s %d", names[month - 1], year);
    printf("%*s%s\n", (int)(20 - strlen(title)) / 2, "", title);
    puts("Su Mo Tu We Th Fr Sa");

    first = day_of_week(year, month, 1);
    n = days_in(month, year);
    for (col = 0; col < first; col++)        /* blank slots before the 1st */
        fputs(col ? "   " : "  ", stdout);
    for (d = 1; d <= n; d++, col++) {
        if (col == 7) {
            putchar('\n');
            col = 0;
        }
        printf(col ? " %2d" : "%2d", d);    /* one space separates slots */
    }
    putchar('\n');
    return 0;
}
