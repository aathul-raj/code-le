#include "test.h"

int glob_match(const char *pat, const char *str);

struct tc { const char *pat, *str; int want; };

static void run(const struct tc *t, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        int got = glob_match(t[i].pat, t[i].str);
        CHECK_MSG(got == t[i].want, "glob_match(\"%s\", \"%s\") = %d, want %d",
                  t[i].pat, t[i].str, got, t[i].want);
    }
}
#define RUN(arr) run(arr, sizeof arr / sizeof arr[0])

static void t_star(void)
{
    static const struct tc t[] = { { "*.c", "main.c", 1 }, { "*.c", "main.h", 0 }, { "*", "", 1 }, { "a*b*c", "aXbYbZc", 1 } };
    (void)codele_quote; /* test.h helper unused here; silence -Wunused-function */
    RUN(t);
}
static void t_qmark(void)
{
    static const struct tc t[] = { { "a?c", "abc", 1 }, { "a?c", "ac", 0 }, { "???", "abc", 1 }, { "?", "", 0 } };
    RUN(t);
}
static void t_class(void)
{
    static const struct tc t[] = { { "[a-c]x", "bx", 1 }, { "[!a-c]x", "bx", 0 }, { "[!a-c]x", "dx", 1 }, { "[abc]", "c", 1 }, { "[abc]", "d", 0 } };
    RUN(t);
}
static void t_whole_string(void)
{
    static const struct tc t[] = {
        { "abc", "abc", 1 }, { "abc", "abcd", 0 }, { "abc", "ab", 0 }, { "", "", 1 }, { "", "a", 0 },
        { "a*", "a", 1 }, { "*a", "ba", 1 }, { "*a", "ab", 0 }, { "a", "", 0 },
    };
    RUN(t);
}
static void t_backtrack(void)
{
    static const struct tc t[] = {
        { "*aab", "aaab", 1 }, { "*abc", "ababc", 1 }, { "a*abc", "aabababc", 1 }, { "*a*b", "xxaxxbxb", 1 },
        { "*ab*cd", "abxabcxcd", 1 }, { "*ab*cd", "abxabcxc", 0 }, { "*.tar.gz", "x.tar.tar.gz", 1 },
    };
    RUN(t);
}
static void t_multi_star(void)
{
    static const struct tc t[] = {
        { "**", "", 1 }, { "***a", "a", 1 }, { "a**b", "ab", 1 }, { "*?*", "", 0 }, { "*?*", "x", 1 },
        { "*?", "", 0 }, { "?*?", "ab", 1 }, { "?*?", "a", 0 },
    };
    RUN(t);
}
static void t_bracket_rules(void)
{
    static const struct tc t[] = {
        { "[]]", "]", 1 }, { "[]a]", "a", 1 }, { "[]a]", "]", 1 }, { "[]a]", "b", 0 },
        { "[!]]", "]", 0 }, { "[!]]", "x", 1 }, { "[a-]", "-", 1 }, { "[a-]", "a", 1 }, { "[a-]", "b", 0 },
        { "[-a]", "-", 1 }, { "[!-]", "-", 0 }, { "[!-]", "+", 1 },
    };
    RUN(t);
}
static void t_ranges(void)
{
    static const struct tc t[] = {
        { "[0-9][0-9]", "42", 1 }, { "[0-9]", "a", 0 }, { "[a-zA-Z_]*", "_Id9", 1 }, { "[a-zA-Z_]*", "9Id", 0 },
        { "[!0-9a-f]", "g", 1 }, { "[!0-9a-f]", "e", 0 }, { "[z-a]", "m", 0 }, { "[\x80-\xff]", "\xe9", 1 },
        { "[!\x80-\xff]", "\xe9", 0 }, { "[a-a]", "a", 1 },
    };
    RUN(t);
}
static void t_class_at_end(void)
{
    static const struct tc t[] = { { "a[bc]", "a", 0 }, { "a[!b]", "a", 0 }, { "*[x]", "", 0 }, { "*[x]", "yyx", 1 } };
    RUN(t);
}
static void t_unterminated(void)
{
    static const struct tc t[] = {
        { "[ab", "[ab", 1 }, { "[ab", "a", 0 }, { "[", "[", 1 }, { "x[", "x[", 1 }, { "[!a", "[!a", 1 },
        { "*[", "zz[", 1 }, { "[a-", "[a-", 1 },
    };
    RUN(t);
}
static void t_specials_in_str(void)
{
    static const struct tc t[] = { { "a?c", "a*c", 1 }, { "a*", "a*?[", 1 }, { "[*?]", "*", 1 }, { "[*?]", "x", 0 }, { "?", "\x01", 1 } };
    RUN(t);
}
static void t_pathological(void)
{
    static char str[3001], pat[64];
    int i;
    for (i = 0; i < 3000; i++) str[i] = 'a';
    str[3000] = '\0';
    strcpy(pat, "a*a*a*a*a*a*a*a*a*a*a*a*a*a*a*a*b");
    CHECK(glob_match(pat, str) == 0);
    strcpy(pat, "*a*a*a*a*a*a*a*a*a*a*a*a*a*a*a*a");
    CHECK(glob_match(pat, str) == 1);
    str[2999] = 'b';
    strcpy(pat, "*?*?*?*?*?*?*?*?*?*?*?*?*?*?*?*?*?*c");
    CHECK(glob_match(pat, str) == 0);
}
static void t_long(void)
{
    static char str[4002];
    int i;
    for (i = 0; i < 4000; i++) str[i] = (char)('a' + i % 26);
    str[4000] = '\0';
    CHECK(glob_match("abc*xyz", str) == 0);
    CHECK(glob_match("abc*vwxyzab*v", str) == 1);
    CHECK(glob_match("*[!a-z]*", str) == 0);
    CHECK(glob_match("*klmno*klmno*", str) == 1);
}

TESTS {
    VISIBLE("star", t_star),
    VISIBLE("question mark", t_qmark),
    VISIBLE("character classes", t_class),
    HIDDEN("the whole string must match", t_whole_string),
    HIDDEN("star must backtrack", t_backtrack),
    HIDDEN("several stars in a row and with ?", t_multi_star),
    HIDDEN("] and - as class members, [!]]", t_bracket_rules),
    HIDDEN("ranges, multiple ranges, high bytes", t_ranges),
    HIDDEN("class needs a character", t_class_at_end),
    HIDDEN("unterminated [ is literal", t_unterminated),
    HIDDEN("wildcard characters in the string", t_specials_in_str),
    HIDDEN("pathological many-star pattern", t_pathological),
    HIDDEN("4000-character strings", t_long),
} END_TESTS
