/* One pass with a read pointer r and a write pointer w (w <= r always).
   Each field's value is compacted to w and NUL-terminated; the NUL lands
   on the separator or on a byte we've already read, so nothing is lost. */
int csv_split(char *line, char **fields, int max_fields)
{
    char *r = line, *w = line;
    int n = 0;

    for (;;) {
        if (n == max_fields)
            return -2;
        fields[n++] = w;
        if (*r == '"') {
            r++;
            for (;;) {
                if (*r == '\0')
                    return -1;                  /* unterminated */
                if (*r == '"') {
                    if (r[1] == '"') { *w++ = '"'; r += 2; continue; }
                    r++;                        /* closing quote */
                    break;
                }
                *w++ = *r++;
            }
            if (*r != ',' && *r != '\0')
                return -1;                      /* junk after closing quote */
        } else {
            while (*r != ',' && *r != '\0') {
                if (*r == '"')
                    return -1;                  /* bare quote */
                *w++ = *r++;
            }
        }
        if (*r == '\0') {
            *w = '\0';
            return n;
        }
        r++;                                    /* skip the comma */
        *w++ = '\0';
    }
}
