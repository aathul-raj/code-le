#include <stdio.h>
#include <string.h>

#define MAX 100

static char grid[2][MAX][MAX + 1];

int main(void)
{
    int w, h, n, x, y, g, cur = 0;

    if (scanf("%d %d %d", &w, &h, &n) != 3)
        return 0;
    for (y = 0; y < h; y++)
        if (scanf("%100s", grid[0][y]) != 1)
            return 0;

    for (g = 0; g < n; g++) {
        char (*a)[MAX + 1] = grid[cur], (*b)[MAX + 1] = grid[cur ^ 1];
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                int dx, dy, live = 0;
                for (dy = -1; dy <= 1; dy++)
                    for (dx = -1; dx <= 1; dx++) {
                        /* + w before % keeps the index non-negative: C's % of
                           a negative number is negative. */
                        int nx = (x + dx + w) % w, ny = (y + dy + h) % h;
                        if ((dx || dy) && a[ny][nx] == '#')
                            live++;
                    }
                b[y][x] = live == 3 || (live == 2 && a[y][x] == '#') ? '#' : '.';
            }
            b[y][w] = '\0';
        }
        cur ^= 1;   /* the new generation becomes current; never update in place */
    }
    for (y = 0; y < h; y++)
        puts(grid[cur][y]);
    return 0;
}
