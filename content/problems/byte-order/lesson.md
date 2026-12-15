### Byte order

A 32-bit value is four bytes, and something has to decide which one comes
first in memory or in a file. For `0x11223344`:

```
                     offset:  0    1    2    3
little-endian (LE):          44   33   22   11     least significant first
big-endian (BE):             11   22   33   44     most significant first
```

x86, ARM (in practice) and WebAssembly are little-endian. Network protocols
(TCP/IP headers, hence "network byte order") and many file formats (PNG,
JPEG) are big-endian. Others, like ZIP, BMP and WAV, are little-endian.
Every binary format **states** its byte order, and your code has to follow
the format, not the machine.

### Don't ask the machine, compute

The tempting way to read a 32-bit value is `*(uint32_t *)p`. It reads in
**the machine's** byte order, so it gives a different answer on different
machines. It can also fault on misaligned addresses, and it breaks C's
aliasing rules. Instead, build the value from individual bytes with shifts.
The arithmetic means the same on every machine, so the code is portable by
construction:

```c
uint32_t load_le32(const uint8_t *p)
{
    return (uint32_t)p[0]
         | (uint32_t)p[1] << 8
         | (uint32_t)p[2] << 16
         | (uint32_t)p[3] << 24;
}

void store_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;           /* conversion to uint8_t keeps the low 8 bits */
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}
```

Big-endian is the same with the byte indices reversed. Compilers recognise
this pattern and turn it into a single load instruction (plus a byte swap if
needed), so it costs nothing.

### Why every byte is cast before shifting

`p[3]` is a `uint8_t`, and integer promotion turns it into an **`int`**
before the shift. If `p[3]` is `0x80`, then `0x80 << 24` is 2^31, which
doesn't fit in a 32-bit `int`: signed overflow, undefined. For a 64-bit load
it's worse: `p[7] << 56` shifts a 32-bit `int` by more than its width, which
is undefined and in practice gives garbage (here, WebAssembly computes
`56 % 32` and shifts by 24). Converting each byte to the **result type**
first makes every shift legal and every bit land where it belongs.

### Signed values from unsigned bits

A format's signed field is a two's complement bit pattern. Load it as
unsigned, then convert. `(int32_t)u` for `u > INT32_MAX` is
implementation-defined in C17: every compiler you'll meet gives the
two's complement answer, and C23 requires it. A fully portable spelling uses
only conversions that are defined for every value:

```c
int32_t to_signed(uint32_t u)
{
    return u <= INT32_MAX ? (int32_t)u : -(int32_t)(UINT32_MAX - u) - 1;
}
```

For `u = 0xFFFFFFFE`: `UINT32_MAX - u` is 1, so the result is -1 - 1 = -2.

### Parsing a record

A binary header is a list of fields at fixed offsets. Check the length
**before** reading anything, check the magic bytes, then load each field from
`buf + offset` with the matching function. Don't try to `memcpy` the bytes
into a struct: the compiler may put padding between members, and the
machine's byte order may differ from the format's.
