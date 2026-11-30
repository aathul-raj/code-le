#include "test.h"

int csv_split(char *line, char **fields, int max_fields);

static char line[2048];
static char *f[64];

/* Split a copy of in; expect want_n fields equal to want[] (or the error code
   want_n < 0), and no writes to fields[max..]. */
static void split_is(const char *in, int max, int want_n, const char *const *want)
{
    int n, i;
    strcpy(line, in);
    for (i = 0; i < 64; i++) f[i] = (char *)0x1;
    n = csv_split(line, f, max);
    CHECK_INT(n, want_n);
    for (i = 0; i < want_n; i++) {
        CHECK_MSG(f[i] >= line && f[i] < line + sizeof line, "fields[%d] does not point into line", i);
        CHECK_STR(f[i], want[i]);
    }
    for (i = max; i < 64; i++)
        CHECK_MSG(f[i] == (char *)0x1, "wrote fields[%d], beyond max_fields=%d", i, max);
}
#define S(in, ...) do { static const char *const w_[] = { __VA_ARGS__ }; \
    split_is(in, 64, (int)(sizeof w_ / sizeof w_[0]), w_); if (codele_failed) return; } while (0)
#define ERR(in, code) do { split_is(in, 64, code, NULL); if (codele_failed) return; } while (0)

static void t_basic(void)  { S("a,b,c", "a", "b", "c"); }
static void t_quoted(void) { S("a,\"b,c\",d", "a", "b,c", "d"); S("\"say \"\"hi\"\"\",x", "say \"hi\"", "x"); }
static void t_empty_fields(void) { S("a,,", "a", "", ""); }
static void t_errors(void) { ERR("\"abc", -1); ERR("a\"b", -1); }
static void t_empty_line(void) { S("", ""); S("\"\"", ""); }
static void t_trailing_comma(void) { S("x,", "x", ""); S(",", "", ""); S(",,,", "", "", "", ""); }
static void t_spaces_kept(void) { S(" a , b ", " a ", " b "); S("\t", "\t"); }
static void t_only_quotes(void)
{
    S("\"\"\"\"", "\"");                /* """" is a field holding one quote */
    S("\"\"\"\"\"\"", "\"\"");
    S("\"\",\"\"", "", "");
}
static void t_quoted_newline(void) { S("\"line1\nline2\",z", "line1\nline2", "z"); S("\"a\r\nb\"", "a\r\nb"); }
static void t_junk_after_quote(void) { ERR("\"a\"b", -1); ERR("\"a\" ,x", -1); ERR("x,\"a\"\"", -1); ERR(" \"a\"", -1); }
static void t_bare_quote(void) { ERR("ab\"c", -1); ERR("a \"\"", -1); ERR("ok,b\"", -1); }
static void t_unterminated(void) { ERR("\"", -1); ERR("a,\"b\"\"", -1); ERR("\"abc,def", -1); }
static void t_max_fields(void)
{
    static const char *const w[] = { "a", "b", "c" };
    static const char *const empty[] = { "" };
    split_is("a,b,c", 3, 3, w);
    if (codele_failed) return;
    split_is("a,b,c", 2, -2, NULL);
    if (codele_failed) return;
    split_is("a,b,", 2, -2, NULL);
    if (codele_failed) return;
    split_is("", 1, 1, empty);
}
static void t_compaction(void)
{
    /* Quotes collapse, so later fields must shift left without being corrupted. */
    S("\"\"\"\"\"\"\"\",\"x\"\"y\",plain,\"\",end", "\"\"\"", "x\"y", "plain", "", "end");
}
static void t_many(void)
{
    char buf[600];
    int i, n;
    char *p = buf;
    for (i = 0; i < 50; i++) p += snprintf(p, (size_t)(buf + sizeof buf - p), i % 3 == 0 ? "\"%d,\"\"q\"\"\"," : "f%d,", i);
    p[-1] = '\0';
    strcpy(line, buf);
    n = csv_split(line, f, 64);
    CHECK_INT(n, 50);
    for (i = 0; i < 50; i++) {
        char want[32];
        snprintf(want, sizeof want, i % 3 == 0 ? "%d,\"q\"" : "f%d", i);
        CHECK_STR(f[i], want);
    }
}

TESTS {
    VISIBLE("three plain fields", t_basic),
    VISIBLE("quoted fields with commas and doubled quotes", t_quoted),
    VISIBLE("consecutive commas", t_empty_fields),
    VISIBLE("unterminated quote and bare quote", t_errors),
    HIDDEN("empty line and empty quoted field", t_empty_line),
    HIDDEN("trailing comma means a final empty field", t_trailing_comma),
    HIDDEN("spaces are part of the value", t_spaces_kept),
    HIDDEN("fields made only of quotes", t_only_quotes),
    HIDDEN("newlines inside quotes", t_quoted_newline),
    HIDDEN("characters after a closing quote", t_junk_after_quote),
    HIDDEN("quote inside an unquoted field", t_bare_quote),
    HIDDEN("unterminated quoted field", t_unterminated),
    HIDDEN("more fields than max_fields", t_max_fields),
    HIDDEN("in-place compaction across fields", t_compaction),
    HIDDEN("50 mixed fields", t_many),
} END_TESTS
