#include <stddef.h>
#include <stdint.h>

size_t uleb128_encode(uint64_t value, uint8_t out[10])
{
    /* your code here */
    (void)value; (void)out;
    return 0;
}

size_t sleb128_encode(int64_t value, uint8_t out[10])
{
    (void)value; (void)out;
    return 0;
}

size_t uleb128_decode(const uint8_t *in, size_t len, uint64_t *value)
{
    (void)in; (void)len; (void)value;
    return 0;
}

size_t sleb128_decode(const uint8_t *in, size_t len, int64_t *value)
{
    (void)in; (void)len; (void)value;
    return 0;
}
