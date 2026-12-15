#include "problem.h"

uint16_t load_le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (unsigned)p[1] << 8);
}

uint32_t load_be32(const uint8_t *p)
{
    /* Widen each byte before shifting: p[0] << 24 alone would shift an int. */
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | (uint32_t)p[3];
}

uint64_t load_le64(const uint8_t *p)
{
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--)
        v = v << 8 | p[i];
    return v;
}

int32_t load_be32s(const uint8_t *p)
{
    uint32_t u = load_be32(p);
    /* Defined for every u, unlike the implementation-defined (int32_t)u. */
    return u <= INT32_MAX ? (int32_t)u : -(int32_t)(UINT32_MAX - u) - 1;
}

void store_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

void store_le64(uint8_t *p, uint64_t v)
{
    for (int i = 0; i < 8; i++) {
        p[i] = (uint8_t)v;
        v >>= 8;
    }
}

size_t parse_hdr(const uint8_t *buf, size_t len, struct hdr *out)
{
    if (len < 16)
        return 0;
    if (buf[0] != 'C' || buf[1] != 'L' || buf[2] != 'E' || buf[3] != '1')
        return 0;
    out->version = load_le16(buf + 4);
    out->flags = load_le16(buf + 6);
    out->delta = load_be32s(buf + 8);
    out->length = (uint32_t)buf[12] | (uint32_t)buf[13] << 8 | (uint32_t)buf[14] << 16 | (uint32_t)buf[15] << 24;
    return 16;
}
