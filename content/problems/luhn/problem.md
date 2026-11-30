---
title: luhn
summary: validate card-style numbers with the Luhn checksum
kind: prog
topics: [strings, parsing, math]
difficulty: 1
minutes: 10
refs: [ascii]
---

## SYNOPSIS

```
luhn < numbers
```

## DESCRIPTION

Each line of stdin holds one candidate number. For each line print exactly
one of `valid`, `invalid` or `malformed`, followed by a newline.

A line is **malformed** if it contains any byte other than the digits
`0`-`9`, space and `-`, or if it contains fewer than 2 digits. Spaces and
dashes may appear anywhere, in any number, and are ignored. Otherwise apply
the **Luhn check** to the digits in order:

1. Starting from the **rightmost** digit and moving left, double every
   second digit: the 2nd, 4th, 6th, ... digit counting from the right. If a
   doubled value exceeds 9, subtract 9.
2. Sum all digits, doubled and undoubled.
3. The number is `valid` if the sum is a multiple of 10, else `invalid`.

A line is the bytes before a `\n`. If the input does not end in `\n`, the bytes
after the last `\n` are a final line. Input that ends in `\n` has no empty line
after it. An empty line is malformed.

## EXAMPLES

```
4539 1488 0343 6467      valid
79927398713              valid
79927398710              invalid
1234-5678-9012-3456      invalid
4539 1488 0343 646x      malformed
0                        malformed
```

## CONSTRAINTS

- Lines are at most 1000 bytes. A number can have hundreds of digits, more
  than any integer type holds.
