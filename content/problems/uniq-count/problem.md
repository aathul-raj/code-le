---
title: uniq -c
summary: collapse runs of identical lines and count them, lines of any length
kind: prog
reviews: [unbounded-input, heap]
rating: 1650
minutes: 20
refs: [reading-lines, printf, stdio-binary]
---

## SYNOPSIS

```
uniq-c < file
```

## DESCRIPTION

Read lines from stdin. Each maximal run of **adjacent** identical lines is
written once, preceded by the number of lines in the run:

```
printf("%7d %s\n", count, line);
```

that is, the count right-aligned in a field of 7 characters, one space, then
the line without its newline. Non-adjacent duplicates are separate runs.

Details:

- A line is the bytes up to and including a `\n`. If the input does not end
  in `\n`, the bytes after the last `\n` form a final line, and it compares
  equal to a line with the same bytes that did end in `\n`. Input that does
  end in `\n` has no extra empty line after it.
- Lines are compared byte for byte. Leading and trailing spaces, tabs and
  `\r` are significant. An empty line is a line.
- **Lines can be of any length.** Expect lines far longer than any fixed
  buffer you might pick.
- Empty input prints nothing.

## EXAMPLES

```
stdin            stdout
a                      2 a
a                      1 b
b                      2 a
a
a
```

## CONSTRAINTS

- Input contains no `0x00` bytes. It may be several megabytes.
- Keep only the current and previous line in memory.
