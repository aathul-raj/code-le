#include <stdlib.h>
#include "problem.h"

/* Integer Bresenham. Along the major axis we take one step per point; the
   minor offset after k steps must be round_half_up(k * minor / major).
   e tracks 2*k*minor + major - 2*major*offset, which stays in [0, 2*major):
   when it reaches 2*major the rounded offset has gone up by one. */
size_t bresenham(int x0, int y0, int x1, int y1, struct point *out, size_t cap)
{
    int adx = abs(x1 - x0), ady = abs(y1 - y0);
    int sx = x1 < x0 ? -1 : 1, sy = y1 < y0 ? -1 : 1;
    int xmajor = adx >= ady;
    int major = xmajor ? adx : ady, minor = xmajor ? ady : adx;
    int e = major, k, x = x0, y = y0;
    size_t total = (size_t)major + 1;

    for (k = 0; k <= major && (size_t)k < cap; k++) {
        out[k].x = x;
        out[k].y = y;
        e += 2 * minor;
        if (e >= 2 * major) { /* ties (e == 2*major) step: round half up */
            e -= 2 * major;
            if (xmajor) y += sy; else x += sx;
        }
        if (xmajor) x += sx; else y += sy;
    }
    return total;
}
