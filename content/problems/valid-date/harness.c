#include "test.h"
#include <stdbool.h>
#include <limits.h>

bool is_leap(int year);
int days_in_month(int year, int month);
bool valid_date(int year, int month, int day);

static void t_leap_examples(void)
{
    CHECK(is_leap(2024));
    CHECK(!is_leap(2023));
    CHECK(is_leap(2000));
}
static void t_month_examples(void)
{
    CHECK_INT(days_in_month(2023, 2), 28);
    CHECK_INT(days_in_month(2024, 2), 29);
    CHECK_INT(days_in_month(2024, 1), 31);
    CHECK_INT(days_in_month(2024, 4), 30);
}
static void t_valid_examples(void)
{
    CHECK(valid_date(2024, 2, 29));
    CHECK(!valid_date(2023, 2, 29));
    CHECK(!valid_date(2024, 4, 31));
}
static void t_centuries(void)
{
    CHECK_MSG(!is_leap(1900), "1900 is divisible by 100 but not 400: not a leap year");
    CHECK(!is_leap(2100));
    CHECK(!is_leap(1800));
    CHECK(is_leap(1600));
    CHECK(is_leap(400));
}
static void t_small_years(void)
{
    CHECK(!is_leap(1));
    CHECK(is_leap(4));
    CHECK(!is_leap(100));
    CHECK(is_leap(8));
}
static void t_every_month(void)
{
    static const int len[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int m;
    for (m = 1; m <= 12; m++) {
        CHECK_MSG(days_in_month(2023, m) == len[m], "days_in_month(2023, %d): got %d, want %d", m,
                  days_in_month(2023, m), len[m]);
        CHECK_MSG(days_in_month(2024, m) == len[m] + (m == 2), "days_in_month(2024, %d): got %d, want %d", m,
                  days_in_month(2024, m), len[m] + (m == 2));
    }
}
static void t_bad_months(void)
{
    CHECK_INT(days_in_month(2024, 0), 0);
    CHECK_INT(days_in_month(2024, 13), 0);
    CHECK_INT(days_in_month(2024, -1), 0);
    CHECK_INT(days_in_month(2024, INT_MIN), 0);
    CHECK_INT(days_in_month(2024, INT_MAX), 0);
}
static void t_feb_centuries(void)
{
    CHECK(!valid_date(1900, 2, 29));
    CHECK(valid_date(2000, 2, 29));
    CHECK(valid_date(1900, 2, 28));
    CHECK(!valid_date(2024, 2, 30));
}
static void t_day_range(void)
{
    CHECK(!valid_date(2024, 1, 0));
    CHECK(!valid_date(2024, 1, -5));
    CHECK(valid_date(2024, 1, 31));
    CHECK(!valid_date(2024, 1, 32));
    CHECK(!valid_date(2024, 6, 31));
    CHECK(valid_date(2024, 12, 31));
}
static void t_bad_month_dates(void)
{
    CHECK(!valid_date(2024, 0, 1));
    CHECK(!valid_date(2024, 13, 1));
    CHECK(!valid_date(2024, -1, 0));
    CHECK(!valid_date(2024, 0, 0));
}
static void t_year_range(void)
{
    CHECK(!valid_date(0, 1, 1));
    CHECK(valid_date(1, 1, 1));
    CHECK(valid_date(9999, 12, 31));
    CHECK(!valid_date(10000, 1, 1));
    CHECK(!valid_date(-2024, 2, 29));
    CHECK(!valid_date(INT_MIN, 1, 1));
}

TESTS {
    VISIBLE("is_leap examples", t_leap_examples),
    VISIBLE("days_in_month examples", t_month_examples),
    VISIBLE("valid_date examples", t_valid_examples),
    HIDDEN("century years", t_centuries),
    HIDDEN("years 1 to 100", t_small_years),
    HIDDEN("every month, leap and not", t_every_month),
    HIDDEN("months outside 1..12", t_bad_months),
    HIDDEN("February 29 in century years", t_feb_centuries),
    HIDDEN("days outside the month", t_day_range),
    HIDDEN("dates with a bad month", t_bad_month_dates),
    HIDDEN("years outside 1..9999", t_year_range),
} END_TESTS
