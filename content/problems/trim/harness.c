#include "test.h"

char *trim(char *s);
void reverse_range(char *begin, char *end);
void reverse_words(char *s);

static char buf[256];

static void t_trim(void)
{
    char *r;
    strcpy(buf, "  hello world \n");
    r = trim(buf);
    CHECK_MSG(r == buf + 2, "trim returned buf + %d, want buf + 2", (int)(r - buf));
    CHECK_STR(r, "hello world");
}
static void t_range(void)
{
    strcpy(buf, "abcdef");
    reverse_range(buf + 1, buf + 4);
    CHECK_STR(buf, "adcbef");
}
static void t_words(void)
{
    strcpy(buf, "the sky  is blue");
    reverse_words(buf);
    CHECK_STR(buf, "blue is  sky the");
}
static void t_trim_all_space(void)
{
    char *r;
    strcpy(buf, " \t\n\v\f\r");
    memset(buf + 7, 'X', 8);
    r = trim(buf);
    CHECK_MSG(r == buf + 6, "trim of all whitespace returned buf + %d, want buf + 6 (the NUL)", (int)(r - buf));
    CHECK_MSG(buf[0] == ' ' && buf[5] == '\r', "trim modified whitespace-only input");
    CHECK_MSG(buf[7] == 'X', "trim wrote past the terminator");
}
static void t_trim_empty(void)
{
    char *r;
    buf[0] = '\0';
    buf[1] = 'X';
    r = trim(buf);
    CHECK(r == buf);
    CHECK_STR(r, "");
    CHECK(buf[1] == 'X');
}
static void t_trim_nothing(void)
{
    char *r;
    strcpy(buf, "x");
    r = trim(buf);
    CHECK(r == buf);
    CHECK_STR(r, "x");
    strcpy(buf, "a b");
    CHECK_STR(trim(buf), "a b");
}
static void t_trim_keeps_prefix(void)
{
    char *r;
    strcpy(buf, "\t\tkey = value\r\n");
    r = trim(buf);
    CHECK_STR(r, "key = value");
    CHECK_MSG(buf[0] == '\t' && buf[1] == '\t', "trim modified bytes before the result");
    CHECK_MSG(buf[13] == '\0' && buf[14] == '\n', "trim should write exactly one NUL, at buf[13]");
}
static void t_range_edges(void)
{
    strcpy(buf, "abc");
    reverse_range(buf + 1, buf + 1);
    CHECK_STR(buf, "abc");
    reverse_range(buf, buf + 1);
    CHECK_STR(buf, "abc");
    reverse_range(buf, buf + 2);
    CHECK_STR(buf, "bac");
    reverse_range(buf, buf + 3);
    CHECK_STR(buf, "cab");
}
static void t_range_bounds(void)
{
    strcpy(buf, "[0123456789]");
    reverse_range(buf + 1, buf + 11);
    CHECK_STR(buf, "[9876543210]");
    reverse_range(buf + 1, buf + 10);
    CHECK_STR(buf, "[1234567890]");
}
static void t_words_single(void)
{
    strcpy(buf, "word");
    reverse_words(buf);
    CHECK_STR(buf, "word");
    buf[0] = '\0';
    reverse_words(buf);
    CHECK_STR(buf, "");
}
static void t_words_edges(void)
{
    strcpy(buf, " hi there");
    reverse_words(buf);
    CHECK_STR(buf, "there hi ");
    strcpy(buf, "a  b   c ");
    reverse_words(buf);
    CHECK_STR(buf, " c   b  a");
    strcpy(buf, "   ");
    reverse_words(buf);
    CHECK_STR(buf, "   ");
}
static void t_words_long(void)
{
    strcpy(buf, "one two three four five six seven eight nine ten");
    reverse_words(buf);
    CHECK_STR(buf, "ten nine eight seven six five four three two one");
    reverse_words(buf);
    CHECK_STR(buf, "one two three four five six seven eight nine ten");
}

TESTS {
    VISIBLE("trim example", t_trim),
    VISIBLE("reverse_range example", t_range),
    VISIBLE("reverse_words example", t_words),
    HIDDEN("trim all whitespace", t_trim_all_space),
    HIDDEN("trim empty string", t_trim_empty),
    HIDDEN("trim with nothing to trim", t_trim_nothing),
    HIDDEN("trim leaves the prefix alone", t_trim_keeps_prefix),
    HIDDEN("reverse_range: empty, one, two, three", t_range_edges),
    HIDDEN("reverse_range stays inside the range", t_range_bounds),
    HIDDEN("reverse_words: one word, empty", t_words_single),
    HIDDEN("reverse_words: leading, trailing, runs of spaces", t_words_edges),
    HIDDEN("reverse_words twice is the identity", t_words_long),
} END_TESTS
