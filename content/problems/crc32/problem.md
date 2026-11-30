---
title: crc32_update
summary: table-driven CRC-32 as used by zlib, gzip, PNG and Ethernet
kind: fn
topics: [bits, bytes, encoding]
difficulty: 3
minutes: 25
refs: [bitwise-ops, stdint.h]
---

## SYNOPSIS

```c
#include <stddef.h>
#include <stdint.h>

uint32_t crc32_update(uint32_t crc, const void *buf, size_t len);
```

## DESCRIPTION

**crc32_update()** computes the CRC-32 checksum of the *len* bytes at *buf*,
continuing from a previous checksum *crc*. This is the CRC-32 of IEEE 802.3,
zlib's `crc32()`, gzip, PNG and zip. Its parameters, in the usual catalogue
notation, are:

```
width   32
poly    0x04c11db7   (normal form; 0xedb88320 bit-reversed)
init    0xffffffff
refin   true         bytes are processed least significant bit first
refout  true
xorout  0xffffffff
check   0xcbf43926   the CRC of the 9 ASCII bytes "123456789"
```

The *crc* argument and the return value are **finished** checksums, after the
final XOR, exactly like zlib. Pass 0 to start a new checksum. The result of
one call can be passed back in to continue it, so for any split of a buffer
into *A* followed by *B*:

```
crc32_update(crc32_update(0, A, lenA), B, lenB) == crc32_update(0, AB, lenA + lenB)
```

That holds for empty pieces too: with *len* = 0, **crc32_update()** returns
*crc* unchanged.

*buf* may contain any bytes, including `0x00` and bytes above `0x7f`. When
*len* is 0, *buf* may be NULL.

## RETURN VALUE

The updated, finished CRC.

## EXAMPLES

```
crc32_update(0, "", 0)                              -> 0x00000000
crc32_update(0, "a", 1)                             -> 0xe8b7be43
crc32_update(0, "123456789", 9)                     -> 0xcbf43926
crc32_update(0, "The quick brown fox jumps over the lazy dog", 43)
                                                    -> 0x414fa339
crc32_update(crc32_update(0, "1234", 4), "56789", 5) -> 0xcbf43926
```

## CONSTRAINTS

- Use a 256-entry lookup table, built at run time (on first call, or every
  call) or written out as a constant. A bit-at-a-time loop also passes; the
  table is the point of the exercise.
- No zlib, obviously.
