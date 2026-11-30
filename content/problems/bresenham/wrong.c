/* Textbook Bresenham, generalised to all octants with step signs, using the
   usual "if (D > 0)" test. On an exact half-way point D == 0, so it keeps the
   minor coordinate: it rounds ties toward the start instead of the end. */
#include <stdlib.h>
#include "problem.h"

size_t bresenham(int x0, int y0, int x1, int y1, struct point *out, size_t cap)
{
    int adx = abs(x1 - x0), ady = abs(y1 - y0);
    int sx = x1 < x0 ? -1 : 1, sy = y1 < y0 ? -1 : 1;
    int k, x = x0, y = y0, D;

    if (adx >= ady) {
        D = 2 * ady - adx;
        for (k = 0; k <= adx; k++) {
            if ((size_t)k < cap) { out[k].x = x; out[k].y = y; }
            if (D > 0) { y += sy; D -= 2 * adx; }
            D += 2 * ady;
            x += sx;
        }
        return (size_t)adx + 1;
    }
    D = 2 * adx - ady;
    for (k = 0; k <= ady; k++) {
        if ((size_t)k < cap) { out[k].x = x; out[k].y = y; }
        if (D > 0) { x += sx; D -= 2 * ady; }
        D += 2 * adx;
        y += sy;
    }
    return (size_t)ady + 1;
}
