#ifndef BYTE_ORDER_H
#define BYTE_ORDER_H

#include <stddef.h>
#include <stdint.h>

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

#endif
