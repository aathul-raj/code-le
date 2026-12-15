---
title: utf8_count
summary: validate strict UTF-8 and count its code points
kind: fn
introduces: [utf8]
reviews: [bitwise, bytes, state-machines]
rating: 2050
minutes: 20
refs: [utf-8, ascii, stdint.h]
reading:
  - { title: "Joel Spolsky: The Absolute Minimum Every Software Developer Must Know About Unicode", url: "https://www.joelonsoftware.com/2003/10/08/the-absolute-minimum-every-software-developer-absolutely-positively-must-know-about-unicode-and-character-sets-no-excuses/" }
  - { title: "Wikipedia: UTF-8", url: "https://en.wikipedia.org/wiki/UTF-8" }
takeaway: "Text is bytes plus an encoding: in UTF-8 the lead byte gives the sequence length, and validating means rejecting every non-shortest, surrogate, out-of-range or truncated form before trusting the text."
---

## SYNOPSIS

```c
#include <stddef.h>

ptrdiff_t utf8_count(const unsigned char *s, size_t n, size_t *err_off);
```

## DESCRIPTION

**utf8_count()** checks that the *n* bytes at *s* are well-formed UTF-8 and
returns the number of code points they encode.

The input is a byte buffer, not a C string: a `0x00` byte is the valid
encoding of U+0000 and counts as one code point. Never read `s[n]` or beyond.

A byte sequence is well-formed only if every code point is encoded in its
**shortest** form, as one of these patterns (bytes in hex):

```
code points          byte 1   byte 2   byte 3   byte 4
U+0000..U+007F       00..7F
U+0080..U+07FF       C2..DF   80..BF
U+0800..U+0FFF       E0       A0..BF   80..BF
U+1000..U+CFFF       E1..EC   80..BF   80..BF
U+D000..U+D7FF       ED       80..9F   80..BF
U+E000..U+FFFF       EE..EF   80..BF   80..BF
U+10000..U+3FFFF     F0       90..BF   80..BF   80..BF
U+40000..U+FFFFF     F1..F3   80..BF   80..BF   80..BF
U+100000..U+10FFFF   F4       80..8F   80..BF   80..BF
```

Anything else is an error. In particular, reject:

- a continuation byte (`80`..`BF`) where a sequence should start;
- the bytes `C0`, `C1` and `F5`..`FF`, which can never appear;
- **overlong** encodings, such as `C0 AF` or `E0 80 AF` for `/`;
- UTF-16 **surrogates** U+D800..U+DFFF (`ED A0 80` .. `ED BF BF`);
- code points above U+10FFFF (`F4 90 80 80` and up);
- a sequence **truncated** by a non-continuation byte or by the end of input.

## RETURN VALUE

The number of code points, if all *n* bytes are well-formed. Otherwise -1,
and if *err_off* is not NULL, `*err_off` is set to the offset of the **first
byte of the first ill-formed sequence**: the lead byte for an overlong,
surrogate, out-of-range or truncated sequence, or the stray byte itself.
On success, `*err_off` is left unchanged.

## EXAMPLES

```
"h\xc3\xa9llo"        n=6  -> 5
"\xe2\x82\xac"        n=3  -> 1                 (U+20AC, euro sign)
"\xf0\x9d\x84\x9e"    n=4  -> 1                 (U+1D11E)
"ab\x80"              n=3  -> -1, *err_off = 2  (stray continuation)
"a\xc0\xaf"           n=3  -> -1, *err_off = 1  (overlong '/')
"x\xe2\x82"           n=3  -> -1, *err_off = 1  (truncated at end)
""                    n=0  -> 0
```

## CONSTRAINTS

- *n* is below 2^31. *err_off* may be NULL.
- O(n) time, no allocation.
