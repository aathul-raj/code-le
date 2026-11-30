/* The matcher from Kernighan & Pike, "The Practice of Programming" (1999),
   chapter 9. Three mutually recursive functions; each one only ever looks
   at the head of re. */

static int matchhere(const char *re, const char *text);

/* c* followed by re: try zero c's, then one, then two, ... (shortest first;
   any order works because we only need a yes/no). */
static int matchstar(int c, const char *re, const char *text)
{
    do {
        if (matchhere(re, text))
            return 1;
    } while (*text != '\0' && (*text++ == c || c == '.'));
    return 0;
}

/* Does re match at the beginning of text? */
static int matchhere(const char *re, const char *text)
{
    if (re[0] == '\0')
        return 1;
    if (re[1] == '*')
        return matchstar(re[0], re + 2, text);
    if (re[0] == '$' && re[1] == '\0')
        return *text == '\0';
    if (*text != '\0' && (re[0] == '.' || re[0] == *text))
        return matchhere(re + 1, text + 1);
    return 0;
}

int match(const char *re, const char *text)
{
    if (re[0] == '^')
        return matchhere(re + 1, text);
    /* do-while, not while: we must also try the empty suffix at the end */
    do {
        if (matchhere(re, text))
            return 1;
    } while (*text++ != '\0');
    return 0;
}
