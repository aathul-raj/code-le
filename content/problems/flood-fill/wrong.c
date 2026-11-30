/* Natural recursive fill. Correct on small grids, but a long region recurses
   once per cell and overflows the (small) call stack. */
#include <stddef.h>

static size_t fill_at(char *grid, int w, int h, int x, int y, char old, char fill)
{
    size_t n = 1;
    if (x < 0 || y < 0 || x >= w || y >= h || grid[y * w + x] != old)
        return 0;
    grid[y * w + x] = fill;
    n += fill_at(grid, w, h, x + 1, y, old, fill);
    n += fill_at(grid, w, h, x - 1, y, old, fill);
    n += fill_at(grid, w, h, x, y + 1, old, fill);
    n += fill_at(grid, w, h, x, y - 1, old, fill);
    return n;
}

size_t flood_fill(char *grid, int w, int h, int x, int y, char fill)
{
    char old;
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h)
        return 0;
    old = grid[y * w + x];
    if (old == fill)
        return 0;
    return fill_at(grid, w, h, x, y, old, fill);
}
