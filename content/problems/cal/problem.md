---
title: cal
summary: print a month calendar, Gregorian leap years and all
kind: prog
reviews: [conditionals, loops, program]
rating: 1000
minutes: 25
refs: [argv, printf]
---

## SYNOPSIS

```
cal MONTH YEAR
```

## DESCRIPTION

Print the calendar for one month, in the layout of `cal -h`. The month and
year come from the command line: `argv[1]` is the month (`1`-`12`) and
`argv[2]` the year (`1`-`9999`), both decimal integers. If either is out of
range, print `cal: invalid date` and nothing else. Exit with status 0 either
way.

Use the **proleptic Gregorian calendar** for every year: the Gregorian leap
year rule applies all the way back to year 1, and there is no 1752 (or 1582)
calendar reform gap. A year is a leap year if it is divisible by 4, except
that years divisible by 100 are not, except that years divisible by 400 are.

### Layout

Weeks start on Sunday. Every line is 20 columns wide.

1. A title, `MonthName YEAR`, centred: prefixed by `(20 - L) / 2` spaces
   (integer division) where *L* is the title's length. The month name is the
   full English name with a capital first letter; the year has no leading
   zeros.
2. The header `Su Mo Tu We Th Fr Sa`.
3. One line per week. Each day occupies a 2-character slot, right-aligned
   (`" 1"`, `"28"`), and slots are separated by one space, so Sunday is
   columns 1-2, Monday 4-5, and so on. Slots before the 1st are blank. The
   last week line ends after the month's last day.

Print only as many week lines as the month needs (4, 5 or 6). Trailing spaces
at the end of a line are ignored by the checker.

## EXAMPLES

```
$ cal 2 2024
   February 2024
Su Mo Tu We Th Fr Sa
             1  2  3
 4  5  6  7  8  9 10
11 12 13 14 15 16 17
18 19 20 21 22 23 24
25 26 27 28 29
```

## CONSTRAINTS

- Do not use `<time.h>`. Compute the day of the week yourself.
