/* Bug: boxes are numbered down the columns (1 4 7 / 2 5 8 / 3 6 9) instead
   of in reading order. */
#include <stdio.h>

static char grid[9][9];

/* Reads the grid strictly. Returns 1 if the input is well formed. */
static int read_grid(void)
{
    int r, c, ch;

    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            ch = getchar();
            if (ch != '.' && (ch < '1' || ch > '9'))
                return 0;           /* also catches EOF and short lines */
            grid[r][c] = (char)ch;
        }
        ch = getchar();
        if (ch == '\n')
            continue;
        return r == 8 && ch == EOF; /* only the last newline may be missing */
    }
    return getchar() == EOF;        /* nothing after the 9th line */
}

/* Each unit is described by a function from index 0..8 to a cell. A bitmask
   of the digits seen so far detects a repeat. */
static int unit_ok(int kind, int u)
{
    unsigned seen = 0;
    int i;

    for (i = 0; i < 9; i++) {
        int r, c;
        unsigned bit;
        if (kind == 0) { r = u; c = i; }
        else if (kind == 1) { r = i; c = u; }
        else { r = u % 3 * 3 + i / 3; c = u / 3 * 3 + i % 3; }
        if (grid[r][c] == '.')
            continue;
        bit = 1u << (grid[r][c] - '0');
        if (seen & bit)
            return 0;
        seen |= bit;
    }
    return 1;
}

int main(void)
{
    static const char *const names[3] = { "row", "col", "box" };
    int kind, u;

    if (!read_grid()) {
        puts("malformed");
        return 0;
    }
    for (kind = 0; kind < 3; kind++)
        for (u = 0; u < 9; u++)
            if (!unit_ok(kind, u)) {
                printf("invalid %s %d\n", names[kind], u + 1);
                return 0;
            }
    puts("valid");
    return 0;
}
