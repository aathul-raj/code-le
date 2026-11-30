/* Plausible bug: treats subnormals as having a fixed exponent of -126 (or
   -127) and leaves the fraction unnormalised, as if the implicit bit were
   simply absent. Normals, zeros, infs and NaNs are all right. */
#include <stdint.h>
#include <string.h>
#include "problem.h"

void float_dissect(float x, struct fparts *out)
{
    uint32_t bits;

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
        out->cls = FC_SUBNORMAL;
        out->exp = -126;
        out->significand = out->fraction;
    }
}
