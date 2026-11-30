---
title: sudoku-check
summary: validate a partially filled sudoku grid and name the first broken unit
kind: prog
topics: [parsing, algorithms, bits]
difficulty: 2
minutes: 15
refs: [ascii, bitwise-ops]
---

## SYNOPSIS

```
sudoku-check < grid
```

## DESCRIPTION

Read a sudoku grid from stdin and report whether any row, column or box
contains the same digit twice. The grid need not be complete: empty cells
are allowed and never conflict with anything. This checks consistency only;
it does not ask whether the puzzle is solvable.

### Input

Exactly 9 lines of exactly 9 characters each. Every character is a digit
`1`-`9` or `.` (an empty cell). Each line ends in `\n`, except that the `\n`
after the 9th line is optional. Nothing may follow the 9th line.

If the input deviates from this in any way (fewer or more lines, an empty
10th line, a line of the wrong length, `0`, a space, `\r` or any other byte),
print `malformed`.

### Output

Check the units in this order, and print the **first** one that contains a
repeated digit:

1. rows 1 to 9, top to bottom: `invalid row R`
2. then columns 1 to 9, left to right: `invalid col C`
3. then boxes 1 to 9: `invalid box B`

Boxes are the nine 3x3 blocks, numbered in reading order:

```
1 2 3
4 5 6
7 8 9
```

so box 2 is rows 1-3, columns 4-6, and box 4 is rows 4-6, columns 1-3. If no
unit has a repeat, print `valid`.

Every row is checked before any column, so a row conflict is reported even if
a column conflict involves cells nearer the top-left.

## EXAMPLES

```
53..7....
6..195...
.98....6.
8...6...3
4..8.3..1
7...2...6
.6....28.
...419..5
....8..79      ->  valid
```

Changing the last row to `....8..77` gives `invalid row 9`.
