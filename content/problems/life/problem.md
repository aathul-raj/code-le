---
title: life
summary: run Conway's Game of Life on a wrapping grid
kind: prog
topics: [simulation, data-structures]
difficulty: 3
minutes: 20
refs: [stdio-binary]
---

## SYNOPSIS

```
life < board
```

## DESCRIPTION

Read a board from stdin, advance it *N* generations of Conway's Game of Life,
and print the result.

### Input

The first line is `W H N`: three decimal integers separated by single spaces,
with `1 <= W <= 100`, `1 <= H <= 100` and `0 <= N <= 1000`. Then follow *H*
lines of exactly *W* characters each, `#` for a live cell and `.` for a dead
one. Every line ends in `\n`, except that the last one may not.

### Rules

All cells update **simultaneously**: the next generation is computed
entirely from the current one. For each cell, count its live neighbours
among the 8 surrounding positions. Then:

- a live cell with 2 or 3 live neighbours stays alive; otherwise it dies;
- a dead cell with exactly 3 live neighbours becomes alive.

The board is a **torus**: the neighbour of column `W - 1` to the right is
column `0`, the neighbour of row `0` above is row `H - 1`, and so on for
diagonals. Formally, the neighbours of `(x, y)` are the 8 positions
`((x + dx) mod W, (y + dy) mod H)` for `dx, dy` in `{-1, 0, 1}`, not both
zero, where `mod` gives a result in `[0, W)` even for `x + dx = -1`. They are
counted **with multiplicity**: on a board narrower or shorter than 3 cells,
several of the 8 positions are the same cell (possibly the cell itself), and
each occurrence counts.

### Output

Print the board after *N* generations in the input format, without the
header: *H* lines of *W* characters, each followed by `\n`.

## EXAMPLES

A blinker, one generation:

```
stdin:              stdout:
5 5 1
.....               .....
..#..               .....
..#..               .###.
..#..               .....
.....               .....
```

## CONSTRAINTS

- The target's call stack is only 8 KiB. Keep the boards static or on the
  heap.
