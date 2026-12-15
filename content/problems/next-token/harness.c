#include "test.h"

char *next_token(char **cursor, const char *delims);
size_t split(char *s, const char *delims, char **fields, size_t max);

static char buf[256];
static char *f[16];

static void t_tokens(void)
{
    char *cur = strcpy(buf, "a,b,,c");
    CHECK_STR(next_token(&cur, ","), "a");
    CHECK_MSG(cur == buf + 2, "cursor should point just after the first comma");
    CHECK_STR(next_token(&cur, ","), "b");
    CHECK_STR(next_token(&cur, ","), "");
    CHECK_STR(next_token(&cur, ","), "c");
    CHECK_MSG(cur == NULL, "cursor should be NULL after the last token");
    CHECK(next_token(&cur, ",") == NULL);
}
static void t_split(void)
{
    CHECK_INT(split(strcpy(buf, "usr/local/bin"), "/", f, 8), 3);
    CHECK_STR(f[0], "usr");
    CHECK_STR(f[1], "local");
    CHECK_STR(f[2], "bin");
}
static void t_split_max(void)
{
    CHECK_INT(split(strcpy(buf, "key=a=b=c"), "=", f, 2), 2);
    CHECK_STR(f[0], "key");
    CHECK_STR(f[1], "a=b=c");
}
static void t_points_into(void)
{
    char *cur = strcpy(buf, "xy z");
    char *t = next_token(&cur, " ");
    CHECK_MSG(t == buf, "the token must point into the original string");
    CHECK_MSG(buf[2] == '\0', "the delimiter must be overwritten with NUL");
    CHECK(cur == buf + 3);
}
static void t_empty_string(void)
{
    char *cur;
    buf[0] = '\0';
    cur = buf;
    CHECK_STR(next_token(&cur, ","), "");
    CHECK(cur == NULL);
    CHECK(next_token(&cur, ",") == NULL);
}
static void t_trailing(void)
{
    char *cur = strcpy(buf, "a,");
    CHECK_STR(next_token(&cur, ","), "a");
    CHECK_MSG(cur != NULL && *cur == '\0', "a trailing comma leaves one empty token");
    CHECK_STR(next_token(&cur, ","), "");
    CHECK(cur == NULL);
}
static void t_leading(void)
{
    char *cur = strcpy(buf, ",,x");
    CHECK_STR(next_token(&cur, ","), "");
    CHECK_STR(next_token(&cur, ","), "");
    CHECK_STR(next_token(&cur, ","), "x");
    CHECK(cur == NULL);
}
static void t_multi_delims(void)
{
    CHECK_INT(split(strcpy(buf, "a b\tc;d"), " \t;", f, 8), 4);
    CHECK_STR(f[0], "a");
    CHECK_STR(f[1], "b");
    CHECK_STR(f[2], "c");
    CHECK_STR(f[3], "d");
}
static void t_no_delims(void)
{
    char *cur = strcpy(buf, "a,b c");
    CHECK_STR(next_token(&cur, ""), "a,b c");
    CHECK(cur == NULL);
}
static void t_split_one(void)
{
    CHECK_INT(split(strcpy(buf, "a,b,c"), ",", f, 1), 1);
    CHECK_STR(f[0], "a,b,c");
}
static void t_split_exact(void)
{
    CHECK_INT(split(strcpy(buf, "a,b,c"), ",", f, 3), 3);
    CHECK_STR(f[2], "c");
    CHECK_INT(split(strcpy(buf, "a,b,c"), ",", f, 9), 3);
    CHECK_INT(split(strcpy(buf, "a,,"), ",", f, 9), 3);
    CHECK_STR(f[1], "");
    CHECK_STR(f[2], "");
}
static void t_split_empty(void)
{
    buf[0] = '\0';
    CHECK_INT(split(buf, ",", f, 4), 1);
    CHECK_STR(f[0], "");
}

TESTS {
    VISIBLE("next_token walk", t_tokens),
    VISIBLE("split a path", t_split),
    VISIBLE("split with max 2", t_split_max),
    HIDDEN("tokens point into the string", t_points_into),
    HIDDEN("empty string", t_empty_string),
    HIDDEN("trailing delimiter", t_trailing),
    HIDDEN("leading delimiters", t_leading),
    HIDDEN("several delimiter characters", t_multi_delims),
    HIDDEN("empty delimiter set", t_no_delims),
    HIDDEN("split with max 1", t_split_one),
    HIDDEN("split with room to spare", t_split_exact),
    HIDDEN("split an empty string", t_split_empty),
} END_TESTS
