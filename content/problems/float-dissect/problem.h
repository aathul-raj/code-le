#ifndef FLOAT_DISSECT_H
#define FLOAT_DISSECT_H

#include <stdint.h>

enum fclass { FC_ZERO, FC_SUBNORMAL, FC_NORMAL, FC_INF, FC_NAN };

struct fparts {
    unsigned sign;        /* sign bit: 0 or 1 */
    unsigned biased;      /* raw 8-bit exponent field, 0..255 */
    uint32_t fraction;    /* raw 23-bit fraction field */
    enum fclass cls;      /* what kind of value this is */
    int exp;              /* unbiased exponent (see DESCRIPTION) */
    uint32_t significand; /* normalised 24-bit significand (see DESCRIPTION) */
};

void float_dissect(float x, struct fparts *out);

#endif
