---
title: ring_buffer
summary: a byte ring buffer with free-running counters and an overwrite mode
kind: fn
introduces: [invariants]
reviews: [bitwise, conversions, structs, bytes]
rating: 1900
minutes: 25
refs: [stdint.h, twos-complement]
reading:
  - { title: "Juho Snellman: I've been writing ring buffers wrong all these years", url: "https://www.snellman.net/blog/archive/2016-12-13-ring-buffers/" }
takeaway: "Pick a representation whose invariant makes every state unambiguous (free-running counters: len = head - tail, always), and each operation becomes 'check, copy, advance' with no special cases."
---

## SYNOPSIS

```c
#include "problem.h"

typedef struct {
    uint8_t *buf;   /* caller's storage, cap bytes */
    uint32_t cap;   /* a power of two */
    uint32_t head;  /* free-running: total bytes ever written */
    uint32_t tail;  /* free-running: total bytes ever consumed or dropped */
} Ring;

int      ring_init(Ring *r, uint8_t *storage, uint32_t cap);
uint32_t ring_len(const Ring *r);
uint32_t ring_write(Ring *r, const void *src, uint32_t n);
uint32_t ring_write_overwrite(Ring *r, const void *src, uint32_t n);
uint32_t ring_read(Ring *r, void *dst, uint32_t n);
uint32_t ring_peek(const Ring *r, void *dst, uint32_t n);
```

## DESCRIPTION

A FIFO of bytes stored in *cap* bytes of caller-supplied storage. *head* and
*tail* are **free-running counters**: they only ever increase, and they are
never reduced modulo *cap*. They wrap naturally from `UINT32_MAX` to 0.

- The number of stored bytes is `head - tail`, computed in `uint32_t`.
- Stream byte number *k* (as counted by *head*/*tail*) is stored at
  `buf[k & (cap - 1)]`.
- The oldest stored byte is number *tail*; the next byte written becomes
  number *head*.

**ring_init()** sets `buf = storage`, `cap = cap`, `head = tail = 0`, and
returns 0. If *cap* is not a power of two (0 is not), it returns -1 and does
not touch *r*. The largest valid *cap* is 2^31.

**ring_len()** returns the number of stored bytes.

**ring_write()** appends as many bytes from *src* as fit, up to *n*, and
returns how many it appended. It never discards stored data, so on a full
ring it returns 0.

**ring_write_overwrite()** appends all *n* bytes. When there is not enough
room, it first discards the oldest stored bytes (advancing *tail*). If *n*
exceeds *cap*, only the **last** *cap* bytes of *src* are kept and the ring
ends up full. In every case *head* advances by exactly *n*. It returns the
number of **previously stored** bytes that were discarded.

**ring_read()** removes up to *n* of the oldest bytes, copies them to *dst*
in order, and returns how many it copied.

**ring_peek()** copies like **ring_read()** but leaves the ring unchanged.

The caller may set *head* and *tail* to any equal value on an empty ring
(the tests start them just below `UINT32_MAX`). Your code must work no matter
where the counters are.

## RETURN VALUE

See above. All counts are in bytes.

## EXAMPLES

```
uint8_t st[8];  ring_init(&r, st, 8);
ring_write(&r, "abcdef", 6)        -> 6     len 6
ring_read(&r, out, 4)              -> 4     out = "abcd", len 2
ring_write(&r, "0123456789", 10)   -> 6     ring holds "ef012345"
ring_write_overwrite(&r, "XYZ", 3) -> 3     drops "ef0", holds "12345XYZ"
ring_peek(&r, out, 100)            -> 8     out = "12345XYZ", len still 8
ring_init(&r, st, 6)               -> -1

r.head = r.tail = 0xfffffffe;   /* counters about to wrap */
ring_write(&r, "hi!", 3)           -> 3     'h' in st[6], 'i' in st[7], '!' in st[0]
ring_len(&r)                       -> 3     (head is now 1)
```

## CONSTRAINTS

- Do not write outside `buf[0 .. cap-1]`, and do not allocate.
- *src* and *dst* never overlap the storage. *n* may be 0.
- `memcpy` is allowed. No operation needs more than two copies.
