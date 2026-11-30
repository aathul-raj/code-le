---
title: utf-8(7)
summary: the UTF-8 encoding of Unicode, byte by byte
---

## DESCRIPTION

Unicode assigns each character a **code point**, an integer from U+0000 to
U+10FFFF. UTF-8 encodes a code point as 1 to 4 bytes. ASCII (U+0000-U+007F)
is encoded as itself, so every ASCII file is also UTF-8.

## ENCODING

```
code point range     bits  byte 1     byte 2     byte 3     byte 4
U+0000..U+007F         7   0xxxxxxx
U+0080..U+07FF        11   110xxxxx   10xxxxxx
U+0800..U+FFFF        16   1110xxxx   10xxxxxx   10xxxxxx
U+10000..U+10FFFF     21   11110xxx   10xxxxxx   10xxxxxx   10xxxxxx
```

The `x` bits hold the code point, most significant first. Bytes `80`-`BF`
(`10xxxxxx`) are **continuation bytes** and never start a sequence, so a
decoder can resynchronise at any lead byte.

```c
/* encode cp (already known valid) into o[], return byte count */
if (cp < 0x80)       { o[0] = cp; return 1; }
if (cp < 0x800)      { o[0] = 0xC0 | cp >> 6;  o[1] = 0x80 | (cp & 0x3F); return 2; }
if (cp < 0x10000)    { o[0] = 0xE0 | cp >> 12; o[1] = 0x80 | (cp >> 6 & 0x3F);
                       o[2] = 0x80 | (cp & 0x3F); return 3; }
o[0] = 0xF0 | cp >> 18; o[1] = 0x80 | (cp >> 12 & 0x3F);
o[2] = 0x80 | (cp >> 6 & 0x3F); o[3] = 0x80 | (cp & 0x3F); return 4;
```

## WELL-FORMED SEQUENCES

RFC 3629 (and Unicode Table 3-7) allow only these byte sequences:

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

These ranges exclude:

- **Overlong forms**: a code point encoded with more bytes than needed,
  e.g. `C0 AF` for U+002F. `C0` and `C1` can only begin overlong forms.
  Overlongs let a filter that checks for a byte be bypassed, so decoders
  must reject them.
- **Surrogates** U+D800-U+DFFF, which UTF-16 reserves for pairs; they are
  not characters and must not appear in UTF-8 (`ED A0 80`-`ED BF BF`).
- Code points **above U+10FFFF**: `F4 90 80 80` and up, and lead bytes
  `F5`-`FF`.

## EXAMPLES

```
U+0041  A                41
U+00E9  e with acute     C3 A9
U+20AC  euro sign        E2 82 AC
U+FFFD  replacement      EF BF BD
U+1F600 grinning face    F0 9F 98 80
```

## NOTES

Handle bytes as `unsigned char`. A plain `char` may be signed, which makes
`0xC3` compare as negative.

A **byte order mark** (U+FEFF, `EF BB BF`) is a valid code point; UTF-8
has no byte order, and most tools do not expect one.

## SEE ALSO

ascii(7)
