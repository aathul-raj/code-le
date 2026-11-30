/* Plausible bug: the outer loop is "while (*text)", so the empty position
   at the end of text is never tried. match("a*", "") and match("x*$", "abc")
   return 0. */
static int matchhere(const char *re, const char *text);

static int matchstar(int c, const char *re, const char *text)
{
    do {
        if (matchhere(re, text)) return 1;
    } while (*text != '\0' && (*text++ == c || c == '.'));
    return 0;
}

static int matchhere(const char *re, const char *text)
{
    if (re[0] == '\0') return 1;
    if (re[1] == '*') return matchstar(re[0], re + 2, text);
    if (re[0] == '$' && re[1] == '\0') return *text == '\0';
    if (*text != '\0' && (re[0] == '.' || re[0] == *text)) return matchhere(re + 1, text + 1);
    return 0;
}

int match(const char *re, const char *text)
{
    if (re[0] == '^') return matchhere(re + 1, text);
    while (*text) {
        if (matchhere(re, text)) return 1;
        text++;
    }
    return 0;
}
