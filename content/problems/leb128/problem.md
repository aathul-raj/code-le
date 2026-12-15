---
title: leb128
summary: encode and decode the unsigned and signed LEB128 varints of DWARF and wasm
kind: fn
reviews: [serialization, twos-complement, bitwise]
rating: 1700
minutes: 25
refs: [bitwise-ops, twos-complement, stdint.h]
---

## SYNOPSIS

```c
#include <stddef.h>
#include <stdint.h>

size_t uleb128_encode(uint64_t value, uint8_t out[10]);
size_t sleb128_encode(int64_t value, uint8_t out[10]);
size_t uleb128_decode(const uint8_t *in, size_t len, uint64_t *value);
size_t sleb128_decode(const uint8_t *in, size_t len, int64_t *value);
```

## DESCRIPTION

LEB128 ("little-endian base 128") stores an integer in a variable number of
bytes. The number is cut into 7-bit groups, **least significant group
first**. Each group goes in the low 7 bits of one byte. Bit 7 (`0x80`) is the
*continuation bit*: it is 1 on every byte except the last.

**Unsigned LEB128** encodes the groups of a `uint64_t` until no set bits
remain. **Signed LEB128** encodes a two's complement `int64_t` until every
remaining bit equals the sign, and the sign bit of the last group (bit 6,
`0x40`) equals the sign of the value. A decoder sign-extends from that bit.

```
uleb 624485 = 0x98765:  e5 8e 26
sleb -123456:           c0 bb 78
```

**uleb128_encode()** and **sleb128_encode()** write the **shortest** encoding
of *value* to *out* and return the number of bytes written (1 to 10). They
write nothing past that many bytes.

**uleb128_decode()** and **sleb128_decode()** read one encoded integer from
the first *len* bytes of *in*, store it in *\*value*, and return the number of
bytes consumed. Decoding stops at the first byte whose continuation bit is
clear; any bytes after it are not looked at.

Decoders accept **non-minimal** encodings (redundant padding groups, such as
`80 00` for 0 or `ff 7f` for signed -1), as long as the rules below hold.

A decoder must reject, by returning 0, input that is:

- **truncated**: *len* bytes are all read without reaching a byte whose
  continuation bit is clear, including *len* = 0;
- **too long**: the first 10 bytes all have the continuation bit set (64 bits
  never need more than 10 groups);
- **too big**: a 10th byte carries bits that do not fit in 64 bits. The 10th
  group holds bit 63 only. For unsigned decoding the 10th byte must be `0x00`
  or `0x01`. For signed decoding its upper 6 value bits must all equal bit 63
  (sign extension), so it must be `0x00` or `0x7f`.

## RETURN VALUE

Encoders return the length written, 1-10. Decoders return the bytes consumed,
1-10, or 0 on error, in which case *\*value* is unspecified.

## EXAMPLES

```
uleb128_encode(0)           -> 00                             1
uleb128_encode(128)         -> 80 01                          2
uleb128_encode(UINT64_MAX)  -> ff ff ff ff ff ff ff ff ff 01  10
sleb128_encode(-1)          -> 7f                             1
sleb128_encode(64)          -> c0 00                          2
sleb128_encode(-128)        -> 80 7f                          2

uleb128_decode(e5 8e 26 ff, 4)  -> 624485, returns 3
sleb128_decode(80 7f, 2)        -> -128, returns 2
uleb128_decode(80 80, 2)        -> returns 0 (truncated)
uleb128_decode(ff x9 02, 10)    -> returns 0 (too big)
```

## CONSTRAINTS

- No undefined behaviour: never shift by 64 or more, and never left-shift a
  negative signed value. Do the bit work in `uint64_t`.
