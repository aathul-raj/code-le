#include "test.h"

int match(const char *re, const char *text);

struct tc { const char *re, *text; int want; };

static void run(const struct tc *t, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        int got = match(t[i].re, t[i].text);
        CHECK_MSG(got == t[i].want, "match(\"%s\", \"%s\") = %d, want %d",
                  t[i].re, t[i].text, got, t[i].want);
    }
}
#define RUN(arr) run(arr, sizeof arr / sizeof arr[0])

static void t_literal(void)
{
    static const struct tc t[] = { { "ab", "xaby", 1 }, { "ab", "a b", 0 }, { "abc", "abc", 1 }, { "b", "abc", 1 } };
    (void)codele_quote; /* test.h helper unused here; silence -Wunused-function */
    RUN(t);
}
static void t_anchors(void)
{
    static const struct tc t[] = { { "^ab", "xab", 0 }, { "^ab", "abx", 1 }, { "a.c$", "zzabc", 1 }, { "a.c$", "abcd", 0 } };
    RUN(t);
}
static void t_star(void)
{
    static const struct tc t[] = { { "ca*t", "ct", 1 }, { "ca*t", "caaat", 1 }, { "^a*b$", "aaab", 1 }, { "ca*t", "cbt", 0 } };
    RUN(t);
}
static void t_empty_matches(void)
{
    static const struct tc t[] = {
        { "a*", "", 1 }, { "a*", "bbb", 1 }, { "", "", 1 }, { "", "abc", 1 },
        { "^$", "", 1 }, { "^$", "x", 0 }, { "$", "", 1 }, { "$", "abc", 1 }, { "^", "", 1 },
    };
    RUN(t);
}
static void t_end_position(void)
{
    static const struct tc t[] = { { "x*$", "abc", 1 }, { ".*$", "", 1 }, { "b*$", "aab", 1 }, { "a*$", "", 1 } };
    RUN(t);
}
static void t_dot(void)
{
    static const struct tc t[] = {
        { "a.c", "abc", 1 }, { "a.c", "ac", 0 }, { "...", "ab", 0 }, { "...", "abc", 1 },
        { ".", "", 0 }, { "^.$", "\n", 1 }, { "a.c", "a.c", 1 },
    };
    RUN(t);
}
static void t_dot_star(void)
{
    static const struct tc t[] = {
        { "^.*$", "anything at all", 1 }, { "a.*b", "axxxxb", 1 }, { "a.*b", "axxxx", 0 },
        { "^a.*z$", "abcz", 1 }, { "^a.*z$", "abczq", 0 }, { "x.*y.*z", "_x_y_z_", 1 }, { "x.*y.*z", "_x_z_y_", 0 },
    };
    RUN(t);
}
static void t_star_backtrack(void)
{
    /* The star must give back characters for the rest of the pattern. */
    static const struct tc t[] = {
        { "^a*ab$", "aaab", 1 }, { "^a*a$", "a", 1 }, { "^a*aa$", "a", 0 }, { "^.*c$", "abcabc", 1 },
        { "^a*b*c*$", "aabbbc", 1 }, { "^a*b*c*$", "aabbcb", 0 }, { "^x*y*$", "", 1 },
    };
    RUN(t);
}
static void t_literal_specials(void)
{
    static const struct tc t[] = {
        { "a^b", "a^b", 1 }, { "a^b", "ab", 0 }, { "a$b", "a$b", 1 }, { "a$b", "a", 0 },
        { "*a", "*a", 1 }, { "*a", "a", 0 }, { "^*a", "*a", 1 }, { "^*a", "x*a", 0 },
        { "$$", "cost$", 1 }, { "$$", "cost$x", 0 },
    };
    RUN(t);
}
static void t_anchor_both(void)
{
    static const struct tc t[] = {
        { "^abc$", "abc", 1 }, { "^abc$", "abcc", 0 }, { "^abc$", "aabc", 0 }, { "^ab*c$", "ac", 1 }, { "^b*$", "bbbb", 1 },
    };
    RUN(t);
}
static void t_no_anchor_search(void)
{
    static const struct tc t[] = {
        { "aab", "aaab", 1 }, { "abab", "abaabab", 1 }, { "b*c", "aaa", 0 }, { "b*c", "aac", 1 }, { "ba*$", "xbaa", 1 },
    };
    RUN(t);
}
/* Compare against a tiny brute-force reference (all start/end pairs). */
static int ref_here(const char *re, const char *t, const char *end)
{
    if (!*re) return t == end;
    if (re[1] == '*') {
        const char *p = t;
        for (;;) {
            if (ref_here(re + 2, p, end)) return 1;
            if (p == end || !(*re == '.' || *p == *re)) return 0;
            p++;
        }
    }
    if (re[0] == '$' && re[1] == '\0') return t == end && *t == '\0';
    return t != end && (*re == '.' || *re == *t) && ref_here(re + 1, t + 1, end);
}
static int ref_match(const char *re, const char *text)
{
    size_t n = strlen(text), i, j;
    int anch = re[0] == '^';
    if (anch) re++;
    for (i = 0; i <= n; i++) {
        for (j = i; j <= n; j++)
            if (ref_here(re, text + i, text + j)) return 1;
        if (anch) break;
    }
    return 0;
}
static uint32_t rng = 99;
static uint32_t rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 16; }
static void t_random(void)
{
    char re[16], text[16];
    int k;
    for (k = 0; k < 3000; k++) {
        int rl = (int)(rnd() % 7), tl = (int)(rnd() % 9), i, o = 0;
        if (rnd() % 3 == 0) re[o++] = '^';
        for (i = 0; i < rl; i++) {
            re[o++] = "ab.a"[rnd() % 4];
            if (rnd() % 3 == 0) re[o++] = '*';
        }
        if (rnd() % 3 == 0) re[o++] = '$';
        re[o] = '\0';
        for (i = 0; i < tl; i++) text[i] = "ab"[rnd() % 2];
        text[tl] = '\0';
        CHECK_MSG(match(re, text) == ref_match(re, text), "match(\"%s\", \"%s\") = %d, want %d",
                  re, text, match(re, text), ref_match(re, text));
    }
}

TESTS {
    VISIBLE("literal characters", t_literal),
    VISIBLE("^ and $ anchors", t_anchors),
    VISIBLE("star", t_star),
    VISIBLE("empty matches", t_empty_matches),
    HIDDEN("empty match at the end of text", t_end_position),
    HIDDEN("dot", t_dot),
    HIDDEN("dot star", t_dot_star),
    HIDDEN("star gives characters back", t_star_backtrack),
    HIDDEN("^ $ * as literals", t_literal_specials),
    HIDDEN("anchored at both ends", t_anchor_both),
    HIDDEN("unanchored search restarts", t_no_anchor_search),
    HIDDEN("3000 random patterns against a brute-force reference", t_random),
} END_TESTS
