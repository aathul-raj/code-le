#include <stdint.h>
#include <string.h>
#include "problem.h"

void float_dissect(float x, struct fparts *out)
{
    uint32_t bits;

    /* memcpy is the portable way to reinterpret the object representation. */
    memcpy(&bits, &x, sizeof bits);
    out->sign = bits >> 31;
    out->biased = (bits >> 23) & 0xffu;
    out->fraction = bits & 0x7fffffu;
    out->exp = 0;
    out->significand = 0;

    if (out->biased == 255) {
        out->cls = out->fraction ? FC_NAN : FC_INF;
    } else if (out->biased != 0) {
        out->cls = FC_NORMAL;
        out->exp = (int)out->biased - 127;
        out->significand = out->fraction | ((uint32_t)1 << 23);
    } else if (out->fraction == 0) {
        out->cls = FC_ZERO;
    } else {
        /* Subnormal: value = F * 2^-149 = 0.F * 2^-126. Shift F left until
           bit 23 is set; each shift doubles it, so lower exp by one. */
        uint32_t m = out->fraction;
        int e = -126;
        while (!(m & ((uint32_t)1 << 23))) {
            m <<= 1;
            e--;
        }
        out->cls = FC_SUBNORMAL;
        out->exp = e;
        out->significand = m;
    }
}
