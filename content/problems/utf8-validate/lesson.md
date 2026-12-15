### Characters are not bytes

**Unicode** assigns a number, a **code point**, to every character: `A` is
U+0041, `é` is U+00E9, `€` is U+20AC, and 😀 is U+1F600. Code points go up to
U+10FFFF. An **encoding** turns code points into bytes. **UTF-8**, used by
almost every file, protocol and web page today, uses 1 to 4 bytes per code
point:

```
code points       bytes   byte 1     byte 2     byte 3     byte 4
U+0000..007F      1       0xxxxxxx
U+0080..07FF      2       110xxxxx   10xxxxxx
U+0800..FFFF      3       1110xxxx   10xxxxxx   10xxxxxx
U+10000..10FFFF   4       11110xxx   10xxxxxx   10xxxxxx   10xxxxxx
```

The `x`s, read left to right, are the code point's bits. Some useful
properties fall out of the design:

- ASCII is unchanged, so every ASCII file is already UTF-8.
- The **lead byte** says how long the sequence is. **Continuation bytes**
  always look like `10xxxxxx` (0x80-0xBF) and never start a sequence, so you
  can always find the start of a character by skipping back over them.
- Bytes 0x00-0x7F never appear inside a multi-byte sequence, so searching
  for `/` or `"` in UTF-8 bytes is safe.

`strlen` counts bytes, not characters: `strlen("é")` is 2.

### Worked example: encoding

Going from code point to bytes is a matter of slicing bits with shifts and
masks:

```c
/* Writes the UTF-8 encoding of cp (<= 0x10FFFF, not a surrogate); returns its length. */
size_t utf8_encode(uint32_t cp, unsigned char out[4])
{
    if (cp < 0x80) {
        out[0] = (unsigned char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (unsigned char)(0xC0 | cp >> 6);
        out[1] = (unsigned char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (unsigned char)(0xE0 | cp >> 12);
        out[1] = (unsigned char)(0x80 | (cp >> 6 & 0x3F));
        out[2] = (unsigned char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (unsigned char)(0xF0 | cp >> 18);
    out[1] = (unsigned char)(0x80 | (cp >> 12 & 0x3F));
    out[2] = (unsigned char)(0x80 | (cp >> 6 & 0x3F));
    out[3] = (unsigned char)(0x80 | (cp & 0x3F));
    return 4;
}
```

`utf8_encode(0xE9, b)` gives `C3 A9`: 0xE9 is `00011 101001`, so the bytes are
`110 00011` and `10 101001`.

### Why validation is subtle

The bit patterns allow more than the encoder ever produces, and every extra
form is a hole:

- **Overlong forms.** `/` (0x2F) fits in one byte, but `C0 AF` also decodes
  to 0x2F. A security filter that blocks `../` in bytes can be bypassed with
  `..\xC0\xAF` if a later stage decodes leniently. This has been a real
  exploit. Only the **shortest** form is valid, which rules out the lead
  bytes C0 and C1 entirely, and limits the second byte after E0 and F0.
- **Surrogates.** U+D800-U+DFFF are reserved for UTF-16's internals and
  aren't characters. Their 3-byte forms start `ED A0`..`ED BF`.
- **Too large.** Anything above U+10FFFF: lead bytes F5-FF, or F4 followed
  by 90 or more.
- **Truncation.** A lead byte promising three continuation bytes followed by
  only two, or by the end of the buffer.

A neat consequence, visible in the table in the problem: only the **second**
byte of a sequence ever has a range narrower than 80-BF, and the lead byte
alone decides that range. You can validate without decoding a single bit.

Read text through `unsigned char`, as always: with a signed `char`, the
byte 0xC3 compares as -61.
