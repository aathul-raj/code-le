---
title: valid_date
summary: leap years, month lengths and calendar dates that really exist
kind: fn
introduces: [conditionals]
reviews: [functions, int-division]
rating: 600
minutes: 15
refs: []
reading:
  - { title: "Wikipedia: Gregorian calendar, leap year rule", url: "https://en.wikipedia.org/wiki/Leap_year#Gregorian_calendar" }
takeaway: Write a rule as conditions in the order a person would check them, return early as soon as the answer is known, and let && and || skip the checks that no longer matter.
---

## SYNOPSIS

```c
#include <stdbool.h>

bool is_leap(int year);
int  days_in_month(int year, int month);
bool valid_date(int year, int month, int day);
```

## DESCRIPTION

These functions use the Gregorian calendar, extended backwards to year 1.

**is_leap()** returns true if *year* is a leap year. The Gregorian rule has
three parts:

1. A year divisible by 4 is a leap year,
2. **except** a year divisible by 100 is not,
3. **except** a year divisible by 400 is a leap year after all.

So 2024 and 2000 are leap years, while 2023 and 1900 are not.

**days_in_month()** returns the number of days in month *month* (1 =
January, 12 = December) of *year*: 31 for January, March, May, July, August,
October and December, 30 for April, June, September and November, and 28 for
February, or 29 in a leap year. If *month* is not in `1 .. 12`, it returns 0.

**valid_date()** returns true if *year*-*month*-*day* is a real date with
*year* in `1 .. 9999`, and false otherwise.

## RETURN VALUE

As described. *year*, *month* and *day* can be any `int`, including 0 and
negative numbers.

## EXAMPLES

```
is_leap(2024)              -> true
is_leap(1900)              -> false
is_leap(2000)              -> true
days_in_month(2023, 2)     -> 28
days_in_month(2024, 2)     -> 29
days_in_month(2024, 13)    -> 0
valid_date(2024, 2, 29)    -> true
valid_date(2023, 2, 29)    -> false
valid_date(2024, 4, 31)    -> false
valid_date(0, 1, 1)        -> false
```

## CONSTRAINTS

- No loops are needed, and no arrays.
