/* Plausible bug: the loop runs "while there is input left", so a trailing
   comma doesn't produce a final empty field (and the empty line has zero
   fields). */
int csv_split(char *line, char **fields, int max_fields)
{
    char *r = line, *w = line;
    int n = 0;

    while (*r) {
        if (n == max_fields) return -2;
        fields[n++] = w;
        if (*r == '"') {
            r++;
            for (;;) {
                if (*r == '\0') return -1;
                if (*r == '"') {
                    if (r[1] == '"') { *w++ = '"'; r += 2; continue; }
                    r++;
                    break;
                }
                *w++ = *r++;
            }
            if (*r != ',' && *r != '\0') return -1;
        } else {
            while (*r != ',' && *r != '\0') {
                if (*r == '"') return -1;
                *w++ = *r++;
            }
        }
        if (*r == ',') r++;
        *w++ = '\0';
    }
    return n;
}
