---
title: trim
summary: strip whitespace and reverse words in place, walking memory with pointers
kind: fn
introduces: [pointer-arith]
reviews: [pointers, strings, chars]
rating: 1150
minutes: 25
refs: [pointers]
reading:
  - { title: "C FAQ, section 6: arrays and pointers", url: "https://c-faq.com/aryptr/index.html" }
takeaway: "Describe a piece of memory as a half-open range [begin, end): its length is end - begin, it is empty when they're equal, and end may point one past the last element but is never dereferenced."
---

## SYNOPSIS

```c
char *trim(char *s);
void  reverse_range(char *begin, char *end);
void  reverse_words(char *s);
```

## DESCRIPTION

In this problem, **whitespace** means the six bytes `' '`, `'\t'`, `'\n'`,
`'\v'`, `'\f'` and `'\r'`.

**trim()** removes leading and trailing whitespace from the string *s* in
place. It writes a `'\0'` immediately after the last non-whitespace
character (if that character isn't already followed by the terminator) and
returns a pointer to the first non-whitespace character. Bytes before the
returned pointer are not modified. If *s* contains only whitespace, or is
empty, **trim()** writes nothing and returns a pointer to the terminating NUL
of *s*.

**reverse_range()** reverses the order of the bytes in the half-open range
`[begin, end)`: the bytes from *begin* up to, but **not including**, *end*.
If `begin == end` the range is empty and nothing happens.

**reverse_words()** reverses the order of the words in the string *s*, in
place. A word is a maximal run of bytes other than `' '`. The letters of each
word stay in their original order. The spaces move too: the whole string is
read as alternating runs of words and spaces, and the order of those runs is
reversed, so the result has the same length as the input. Only `' '`
separates words here.

## RETURN VALUE

**trim()** returns a pointer into *s*.

## EXAMPLES

```
char a[] = "  hello world \n";
trim(a)                  -> "hello world"     (pointer to a + 2; a[13] is now '\0')

char b[] = "   ";
trim(b)                  -> ""                (pointer to b + 3, the NUL)

char c[] = "abcdef";
reverse_range(c + 1, c + 4);     c == "adcbef"

char d[] = "the sky  is blue";
reverse_words(d);                d == "blue is  sky the"

char e[] = " hi there";
reverse_words(e);                e == "there hi "
```

## CONSTRAINTS

- No arrays or allocations other than what you're given. Everything is done
  in place.
- Don't use indexing such as `s[i]` in **reverse_range()**. Write it with
  pointers. (Elsewhere, use whichever you find clearer.)
