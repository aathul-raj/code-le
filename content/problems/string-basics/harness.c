#include "test.h"

size_t my_strlen(const char s[]);
int my_strcmp(const char a[], const char b[]);
void my_strcpy(char dst[], const char src[]);
int last_index_of(const char s[], char c);

static int sign(int x) { return (x > 0) - (x < 0); }

static void t_strlen(void)
{
    CHECK_INT(my_strlen("hello"), 5);
    CHECK_INT(my_strlen(""), 0);
    CHECK_INT(my_strlen("a b\tc\n"), 6);
}
static void t_strcmp(void)
{
    CHECK_INT(sign(my_strcmp("apple", "apply")), -1);
    CHECK_INT(sign(my_strcmp("same", "same")), 0);
    CHECK_INT(sign(my_strcmp("b", "a")), 1);
}
static void t_strcpy(void)
{
    char buf[16];
    memset(buf, 'X', sizeof buf);
    my_strcpy(buf, "hi");
    CHECK_STR(buf, "hi");
}
static void t_last(void)
{
    CHECK_INT(last_index_of("banana", 'a'), 5);
    CHECK_INT(last_index_of("banana", 'b'), 0);
    CHECK_INT(last_index_of("banana", 'z'), -1);
}
static void t_long(void)
{
    static char s[5001];
    int i;
    for (i = 0; i < 5000; i++) s[i] = (char)('a' + i % 26);
    s[5000] = '\0';
    CHECK_INT(my_strlen(s), 5000);
    CHECK_INT(last_index_of(s, 'a'), 4992);
}
static void t_prefix(void)
{
    CHECK_INT(sign(my_strcmp("app", "apple")), -1);
    CHECK_INT(sign(my_strcmp("apple", "app")), 1);
    CHECK_INT(sign(my_strcmp("", "a")), -1);
    CHECK_INT(sign(my_strcmp("a", "")), 1);
    CHECK_INT(sign(my_strcmp("", "")), 0);
}
static void t_case(void)
{
    CHECK_INT(sign(my_strcmp("Zebra", "apple")), -1);
    CHECK_INT(sign(my_strcmp("abc", "abC")), 1);
}
static void t_unsigned(void)
{
    /* "caf\xc3\xa9" is cafe with an accent in UTF-8; byte 0xc3 is 195 */
    CHECK_MSG(my_strcmp("caf\xc3\xa9", "cafz") > 0, "byte 0xc3 must sort after 'z' (compare as unsigned char)");
    CHECK_MSG(my_strcmp("\x7f", "\x80") < 0, "0x7f must sort before 0x80");
    CHECK_MSG(my_strcmp("\xff", "\xfe") > 0, "0xff must sort after 0xfe");
}
static void t_strcpy_exact(void)
{
    char buf[8];
    memset(buf, 'X', sizeof buf);
    my_strcpy(buf, "abcde");
    CHECK_MSG(buf[5] == '\0', "the terminating NUL was not copied");
    CHECK_STR(buf, "abcde");
    CHECK_MSG(buf[6] == 'X' && buf[7] == 'X', "wrote past the terminator");
}
static void t_strcpy_empty(void)
{
    char buf[4] = {'X', 'X', 'X', 'X'};
    my_strcpy(buf, "");
    CHECK_MSG(buf[0] == '\0', "copying \"\" must still write the NUL");
    CHECK_MSG(buf[1] == 'X', "wrote past the terminator");
}
static void t_last_edges(void)
{
    CHECK_INT(last_index_of("", 'a'), -1);
    CHECK_INT(last_index_of("x", 'x'), 0);
    CHECK_INT(last_index_of("abcabc", 'c'), 5);
    CHECK_INT(last_index_of("a.b.c", '.'), 3);
    CHECK_INT(last_index_of("\xc3\xa9t\xc3\xa9", (char)0xa9), 4);
}

TESTS {
    VISIBLE("my_strlen", t_strlen),
    VISIBLE("my_strcmp basics", t_strcmp),
    VISIBLE("my_strcpy basics", t_strcpy),
    VISIBLE("last_index_of", t_last),
    HIDDEN("a 5000-character string", t_long),
    HIDDEN("prefixes and empty strings", t_prefix),
    HIDDEN("uppercase sorts before lowercase", t_case),
    HIDDEN("bytes above 127", t_unsigned),
    HIDDEN("strcpy writes exactly len + 1 bytes", t_strcpy_exact),
    HIDDEN("strcpy of an empty string", t_strcpy_empty),
    HIDDEN("last_index_of edge cases", t_last_edges),
} END_TESTS
