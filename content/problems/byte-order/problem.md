---
title: load_be32
summary: read and write integers in byte buffers in either byte order, then parse a binary header
kind: fn
introduces: [serialization]
reviews: [bytes, conversions, twos-complement, structs]
rating: 1550
minutes: 25
refs: [stdint.h, twos-complement]
reading:
  - { title: "Rob Pike: The byte order fallacy", url: "https://commandcenter.blogspot.com/2012/04/byte-order-fallacy.html" }
takeaway: "A file or network format fixes its byte order; assemble values from bytes with shifts on an unsigned type at least as wide as the result, and your code never needs to know the byte order of the machine it runs on."
---

## SYNOPSIS

```c
#include "problem.h"

uint16_t load_le16(const uint8_t *p);
uint32_t load_be32(const uint8_t *p);
uint64_t load_le64(const uint8_t *p);
int32_t  load_be32s(const uint8_t *p);
void     store_be32(uint8_t *p, uint32_t v);
void     store_le64(uint8_t *p, uint64_t v);

struct hdr {
    uint16_t version;
    uint16_t flags;
    int32_t  delta;
    uint32_t length;
};

size_t parse_hdr(const uint8_t *buf, size_t len, struct hdr *out);
```

## DESCRIPTION

The `load_` functions read an integer from the bytes at *p*, and the
`store_` functions write one there. `le` means **little-endian** (least
significant byte first), `be` means **big-endian** (most significant byte
first), and the number is the width in bits. *p* has no particular
alignment: it can point at any byte.

**load_be32s()** reads a big-endian 32-bit **two's complement** value:
the bytes `ff ff ff fe` mean -2.

**parse_hdr()** parses a 16-byte header at the start of *buf*, which holds
*len* bytes. The layout is:

```
offset  size  field
0       4     magic: the four bytes 'C' 'L' 'E' '1'
4       2     version   unsigned, little-endian
6       2     flags     unsigned, little-endian
8       4     delta     signed two's complement, big-endian
12      4     length    unsigned, little-endian
```

If *len* is at least 16 and the magic matches, it fills in *\*out* and
returns 16, the number of bytes consumed. Otherwise it returns 0 and leaves
*\*out* untouched.

## RETURN VALUE

As described.

## EXAMPLES

```
p = {0x34, 0x12}                      load_le16(p)  -> 0x1234
p = {0x12, 0x34, 0x56, 0x78}          load_be32(p)  -> 0x12345678
p = {0xff, 0xff, 0xff, 0xfe}          load_be32s(p) -> -2
store_be32(p, 0xdeadbeef)             p = {0xde, 0xad, 0xbe, 0xef}
store_le64(p, 0x0102030405060708)     p = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01}

buf = 43 4c 45 31  02 00  01 80  ff ff ff 9c  00 10 00 00
parse_hdr(buf, 16, &h) -> 16   h = {version 2, flags 0x8001, delta -100, length 4096}
```

## CONSTRAINTS

- Assemble and split values with shifts and masks. Don't cast *p* to a wider
  pointer type, and don't `memcpy` into the struct: the struct's layout and
  the machine's byte order are not the file format's.
- The store functions write exactly 4 or 8 bytes.
