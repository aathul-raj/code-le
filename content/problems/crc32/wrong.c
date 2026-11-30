/* Plausible bug: treats the crc argument as the raw register and only
   applies the init value when it is 0. One-shot checksums are correct, but
   chaining feeds a finished (already XORed) value back in as a register, so
   chunked != one-shot. */
#include <stddef.h>
#include <stdint.h>

static uint32_t table[256];
static int table_ready;

static void build_table(void)
{
    uint32_t i;
    int k;
    for (i = 0; i < 256; i++) {
        uint32_t c = i;
        for (k = 0; k < 8; k++)
            c = (c & 1) ? (c >> 1) ^ 0xedb88320u : c >> 1;
        table[i] = c;
    }
    table_ready = 1;
}

uint32_t crc32_update(uint32_t crc, const void *buf, size_t len)
{
    const unsigned char *p = buf;
    uint32_t c = crc ? crc : 0xffffffffu;

    if (!table_ready)
        build_table();
    if (len == 0)
        return crc;
    while (len--)
        c = table[(c ^ *p++) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}
