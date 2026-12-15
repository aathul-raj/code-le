#include "problem.h"

uint16_t load_le16(const uint8_t *p) { (void)p; return 0; }
uint32_t load_be32(const uint8_t *p) { (void)p; return 0; }
uint64_t load_le64(const uint8_t *p) { (void)p; return 0; }
int32_t  load_be32s(const uint8_t *p) { (void)p; return 0; }
void     store_be32(uint8_t *p, uint32_t v) { (void)p; (void)v; }
void     store_le64(uint8_t *p, uint64_t v) { (void)p; (void)v; }

size_t parse_hdr(const uint8_t *buf, size_t len, struct hdr *out)
{
    /* your code here */
    (void)buf; (void)len; (void)out;
    return 0;
}
