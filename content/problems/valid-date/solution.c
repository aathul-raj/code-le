#include <stdbool.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int year, int month)
{
    switch (month) {
    case 1: case 3: case 5: case 7: case 8: case 10: case 12:
        return 31;
    case 4: case 6: case 9: case 11:
        return 30;
    case 2:
        return is_leap(year) ? 29 : 28;
    default:
        return 0;
    }
}

bool valid_date(int year, int month, int day)
{
    if (year < 1 || year > 9999)
        return false;
    /* days_in_month() is 0 for a bad month, so day >= 1 rejects it too. */
    return day >= 1 && day <= days_in_month(year, month);
}
