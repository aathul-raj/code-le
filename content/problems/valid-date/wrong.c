/* Only the first part of the leap year rule. */
#include <stdbool.h>

bool is_leap(int year)
{
    return year % 4 == 0;
}

int days_in_month(int year, int month)
{
    if (month < 1 || month > 12)
        return 0;
    if (month == 2)
        return is_leap(year) ? 29 : 28;
    if (month == 4 || month == 6 || month == 9 || month == 11)
        return 30;
    return 31;
}

bool valid_date(int year, int month, int day)
{
    return year >= 1 && year <= 9999 && day >= 1 && day <= days_in_month(year, month);
}
