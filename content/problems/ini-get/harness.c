#include "test.h"

int ini_get(const char *text, const char *section, const char *key,
            char *out, size_t cap);

#define CANARY 0x5a
static char out[256];

static const char DOC[] =
    "; settings\n"
    "name = demo\n"
    "[server]\n"
    "host = example.org\n"
    "port=8080\n"
    "[client]\n"
    "port = 9\n"
    "[server]\n"
    "port = 443\n";

/* Run on a heap copy so reading past the NUL or writing to text is caught. */
static int get(const char *text, const char *sec, const char *key, size_t cap)
{
    size_t n = strlen(text) + 1;
    char *copy = malloc(n);
    int r;
    memcpy(copy, text, n);
    memset(out, CANARY, sizeof out);
    r = ini_get(copy, sec, key, out, cap);
    if (memcmp(copy, text, n) != 0) r = -100;
    free(copy);
    return r;
}
static int canary_ok(size_t cap)
{
    size_t i;
    for (i = cap; i < sizeof out; i++)
        if ((unsigned char)out[i] != CANARY) return 0;
    return 1;
}
#define GET(text, sec, key, want) do { int r_ = get(text, sec, key, sizeof out); \
    CHECK_MSG(r_ != -100, "text was modified"); \
    CHECK_INT(r_, (int)strlen(want)); CHECK_STR(out, want); } while (0)
#define MISSING(text, sec, key) CHECK_INT(get(text, sec, key, sizeof out), -1)

static void t_examples(void)
{
    GET(DOC, "", "name", "demo");
    GET(DOC, "server", "host", "example.org");
    MISSING(DOC, "client", "host");
}
static void t_last_wins(void) { GET(DOC, "server", "port", "443"); GET(DOC, "client", "port", "9"); }
static void t_too_small(void)
{
    CHECK_INT(get(DOC, "server", "host", 5), -2);
    CHECK_MSG(canary_ok(5), "wrote past cap=5");
}
static void t_exact_fit(void)
{
    CHECK_INT(get(DOC, "server", "host", 12), 11);
    CHECK_STR(out, "example.org");
    CHECK_MSG(canary_ok(12), "wrote past cap=12");
    CHECK_INT(get(DOC, "server", "host", 11), -2);
    CHECK_MSG(canary_ok(11), "wrote past cap=11");
}
static void t_dup_same_section(void)
{
    GET("[a]\nk=1\nk=2\nk = 3\n", "a", "k", "3");
}
static void t_reopened_section(void)
{
    const char *t = "[a]\nx=1\n[b]\nx=2\ny=b\n[a]\ny=a\n";
    GET(t, "a", "x", "1");
    GET(t, "a", "y", "a");
    GET(t, "b", "x", "2");
}
static void t_trimming(void)
{
    const char *t = "  \t[  sp ace\t]  \n\t  key one \t=\t  value with  inner  spaces  \n";
    GET(t, "sp ace", "key one", "value with  inner  spaces");
}
static void t_comments(void)
{
    const char *t = "[s]\n; k = no\n  # k = no\nk = a ; not a comment # nor this\n;[s2]\nj=1\n";
    GET(t, "s", "k", "a ; not a comment # nor this");
    GET(t, "s", "j", "1");
    MISSING(t, "s2", "j");
}
static void t_eq_in_value(void) { GET("url = http://x/?a=b&c=d\n", "", "url", "http://x/?a=b&c=d"); }
static void t_empty_value(void)
{
    int r = get("[s]\nk =\nj=   \n", "s", "k", sizeof out);
    CHECK_INT(r, 0);
    CHECK_STR(out, "");
    GET("[s]\nk =\nj=   \n", "s", "j", "");
    CHECK_INT(get("k=\n", "", "k", 1), 0);
}
static void t_prefixes(void)
{
    const char *t = "[server2]\nhost=no\n[server]\nhostname=no\nhos=no\n";
    MISSING(t, "server", "host");
    MISSING(t, "serve", "host");
    GET(t, "server2", "host", "no");
}
static void t_crlf_no_final_newline(void)
{
    const char *t = "[a]\r\nk = v1\r\n[b]\r\nk = v2";
    GET(t, "a", "k", "v1");
    GET(t, "b", "k", "v2");
    GET("k=end\r", "", "k", "end");
}
static void t_case_and_junk(void)
{
    const char *t = "[S]\nK=1\n[s]\njunk line\n[broken\nk=2\n = orphan\n";
    MISSING(t, "s", "K");
    GET(t, "S", "K", "1");
    GET(t, "s", "k", "2");     /* "[broken" is not a header; still in [s] */
    MISSING(t, "s", "");
}
static void t_global_after_sections(void)
{
    const char *t = "a=top\n[x]\na=in x\n";
    GET(t, "", "a", "top");
    GET(t, "x", "a", "in x");
    MISSING("", "", "a");
    GET("[]\nq=empty name\n", "", "q", "empty name");
}
static void t_long(void)
{
    static char big[20000];
    size_t i, o = 0;
    for (i = 0; i < 300; i++)
        o += (size_t)snprintf(big + o, sizeof big - o, "[s%zu]\nk = value-%zu\n", i % 7, i);
    GET(big, "s3", "k", "value-297");
    GET(big, "s0", "k", "value-294");
}

TESTS {
    VISIBLE("examples from the statement", t_examples),
    VISIBLE("last assignment wins across repeated sections", t_last_wins),
    VISIBLE("value does not fit", t_too_small),
    HIDDEN("value exactly fills cap", t_exact_fit),
    HIDDEN("duplicate keys in one section", t_dup_same_section),
    HIDDEN("section opened twice", t_reopened_section),
    HIDDEN("whitespace trimming of names, keys and values", t_trimming),
    HIDDEN("comment lines vs ; and # inside values", t_comments),
    HIDDEN("value containing '='", t_eq_in_value),
    HIDDEN("empty values are found, length 0", t_empty_value),
    HIDDEN("key and section prefixes don't match", t_prefixes),
    HIDDEN("CRLF and no final newline", t_crlf_no_final_newline),
    HIDDEN("case-sensitive, malformed lines ignored", t_case_and_junk),
    HIDDEN("section \"\" vs keys after headers", t_global_after_sections),
    HIDDEN("300 repeated sections", t_long),
} END_TESTS
