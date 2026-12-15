---
title: hexdump
summary: write hexdump -C, the canonical hex+ASCII display
kind: prog
reviews: [stdin, bytes, conversions]
rating: 1500
minutes: 25
refs: [ascii, printf, stdio-binary]
---

## SYNOPSIS

```
hexdump < file
```

## DESCRIPTION

Write a program that reads **all bytes from stdin** and prints them in the
canonical format of `hexdump -C`. Each output line covers 16 input bytes:

```
00000000  48 65 6c 6c 6f 2c 20 77  6f 72 6c 64 21 0a        |Hello, world!.|
0000000e
```

Field by field:

1. **Offset**: the position of the line's first byte, as 8 lowercase hex digits.
2. **Two spaces**, then the bytes as 2-digit lowercase hex, separated by single
   spaces, with **one extra space after the 8th byte**. On a short final line,
   pad the missing bytes with spaces so the ASCII column still lines up.
3. **Two spaces**, then `|`, then one character per byte: the byte itself if it
   is printable ASCII (`0x20`-`0x7e`), otherwise `.`. Then `|`. The ASCII column
   is *not* padded on a short line.

After the last line, print the **total byte count** as 8 hex digits on a line
by itself. If the input is empty, print nothing at all.

### Squeezing

If a full 16-byte line is **identical to the previous line**, print a single
`*` line instead. Keep suppressing for as long as lines keep repeating, and
print `*` only once per run. The next line that differs is printed normally,
with its true offset.

```
00000000  41 41 41 41 41 41 41 41  41 41 41 41 41 41 41 41  |AAAAAAAAAAAAAAAA|
*
00000040  74 61 69 6c 0a                                    |tail.|
00000045
```

## CONSTRAINTS

- Input may contain any byte, including `0x00`, so read in binary-safe chunks
  (`fread`/`getchar`, not `fgets` + `strlen`).
- A short (final) line never counts as a repeat.

## EXAMPLES

Run with the visible tests to see full expected output.
