---
title: base64
summary: encode and strictly decode RFC 4648 base64
kind: fn
reviews: [bitwise, bytes, serialization]
rating: 1650
minutes: 25
refs: [ascii, stdint.h]
---

## SYNOPSIS

```c
#include <stddef.h>

size_t    b64_encode(const unsigned char *src, size_t n, char *dst);
ptrdiff_t b64_decode(const char *src, size_t len, unsigned char *dst);
```

## DESCRIPTION

Both functions use the standard base64 alphabet of RFC 4648, where index
0-63 maps to:

```
ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/
```

and `=` is the padding character.

**b64_encode()** encodes the *n* bytes at *src* and writes the result to
*dst* as a NUL-terminated string. Every 3 input bytes become 4 characters.
A final group of 1 byte becomes 2 characters plus `==`; a final group of 2
bytes becomes 3 characters plus `=`. The caller guarantees *dst* has room
for `4 * ((n + 2) / 3) + 1` bytes.

**b64_decode()** decodes the *len* characters at *src* (not necessarily
NUL-terminated) into *dst*. It is **strict**. The input is rejected unless
all of these hold:

1. *len* is a multiple of 4.
2. Every character is in the alphabet, except that the **last** group of
   4 may end in `=` or `==`. `=` may not appear anywhere else, and a
   group may not end in `===` or be all `=`. Whitespace is not allowed.
3. **Padding bits are zero.** When the last group is `xx==`, the low 4
   bits of the second character's value must be 0. When it is `xxx=`, the
   low 2 bits of the third character's value must be 0. (Otherwise two
   different strings would decode to the same bytes, e.g. `QQ==` and
   `QR==`.)

The caller guarantees *dst* has room for `len / 4 * 3` bytes. On error,
the contents of *dst* are unspecified, but nothing beyond that size may be
written.

## RETURN VALUE

**b64_encode()** returns the length of the encoded string, not counting the
NUL. **b64_decode()** returns the number of bytes written, or -1 if *src* is
not valid by the rules above.

## EXAMPLES

```
b64_encode("Man", 3)      -> "TWFu"          returns 4
b64_encode("Ma", 2)       -> "TWE="          returns 4
b64_encode("M", 1)        -> "TQ=="          returns 4
b64_encode("", 0)         -> ""              returns 0
b64_decode("TWFu", 4)     -> "Man"           returns 3
b64_decode("TQ==", 4)     -> "M"             returns 1
b64_decode("TQ", 2)       -> -1              (length not a multiple of 4)
b64_decode("TR==", 4)     -> -1              (nonzero padding bits)
b64_decode("TQ==TQ==", 8) -> -1              (padding before the end)
```

## CONSTRAINTS

- Input bytes are arbitrary, including `0x00` and `0x80`-`0xFF`, and so are
  the characters given to the decoder.
- No allocation, O(n) time.
