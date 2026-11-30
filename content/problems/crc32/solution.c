#include <stddef.h>
#include <stdint.h>

/* table[i] is the CRC register after shifting the byte i through the
   reflected polynomial eight times, starting from an all-zero register. */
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
    /* Undo the previous call's final XOR to get the raw register back;
       for crc == 0 this yields the init value 0xffffffff. */
    uint32_t c = crc ^ 0xffffffffu;

    if (!table_ready)
        build_table();
    while (len--)
        c = table[(c ^ *p++) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}
