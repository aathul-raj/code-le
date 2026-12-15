#include "test.h"

size_t my_strlcpy(char *dst, const char *src, size_t size);
size_t my_strlcat(char *dst, const char *src, size_t size);
size_t join_path(char *dst, size_t size, const char *dir, const char *file);

/* Every buffer sits in the middle of an arena of 'Z' guard bytes. */
static char arena[96];
static char *B(void)
{
    memset(arena, 'Z', sizeof arena);
    return arena + 16;
}
static int guarded(size_t size)
{
    size_t i;
    for (i = 0; i < 16; i++) if (arena[i] != 'Z') return 0;
    for (i = 16 + size; i < sizeof arena; i++) if (arena[i] != 'Z') return 0;
    return 1;
}

static void t_cpy(void)
{
    char *b = B();
    CHECK_INT(my_strlcpy(b, "hello", 8), 5);
    CHECK_STR(b, "hello");
    b = B();
    CHECK_INT(my_strlcpy(b, "hello world", 8), 11);
    CHECK_STR(b, "hello w");
    CHECK(guarded(8));
}
static void t_cat(void)
{
    char *b = B();
    strcpy(b, "ab");
    CHECK_INT(my_strlcat(b, "cdefghij", 8), 10);
    CHECK_STR(b, "abcdefg");
    CHECK(guarded(8));
}
static void t_join(void)
{
    char *b = B();
    CHECK_INT(join_path(b, 8, "usr", "bin"), 7);
    CHECK_STR(b, "usr/bin");
    b = B();
    CHECK_INT(join_path(b, 4, "usr", "bin"), 7);
    CHECK_STR(b, "usr");
    CHECK(guarded(4));
}
static void t_cpy_zero(void)
{
    char *b = B();
    CHECK_INT(my_strlcpy(b, "x", 0), 1);
    CHECK_MSG(guarded(0), "size 0: nothing may be written");
}
static void t_cpy_one(void)
{
    char *b = B();
    CHECK_INT(my_strlcpy(b, "abc", 1), 3);
    CHECK_STR(b, "");
    CHECK(guarded(1));
}
static void t_cpy_exact(void)
{
    char *b = B();
    CHECK_INT(my_strlcpy(b, "1234567", 8), 7);
    CHECK_STR(b, "1234567");
    CHECK(guarded(8));
    b = B();
    CHECK_INT(my_strlcpy(b, "12345678", 8), 8);
    CHECK_STR(b, "1234567");
    CHECK(guarded(8));
    b = B();
    CHECK_INT(my_strlcpy(b, "", 8), 0);
    CHECK_STR(b, "");
}
static void t_cat_fit(void)
{
    char *b = B();
    strcpy(b, "abc");
    CHECK_INT(my_strlcat(b, "def", 8), 6);
    CHECK_STR(b, "abcdef");
    CHECK_INT(my_strlcat(b, "g", 8), 7);
    CHECK_STR(b, "abcdefg");
    CHECK_INT(my_strlcat(b, "h", 8), 8);
    CHECK_STR(b, "abcdefg");
    CHECK(guarded(8));
}
static void t_cat_unterminated(void)
{
    char *b = B();
    memcpy(b, "abcd", 4);              /* no NUL in the first 4 bytes */
    CHECK_INT(my_strlcat(b, "xyz", 4), 7);
    CHECK_MSG(memcmp(b, "abcd", 4) == 0 && guarded(4), "full unterminated dst: must write nothing");
    b = B();
    CHECK_INT(my_strlcat(b, "xyz", 0), 3);
    CHECK(guarded(0));
}
static void t_cat_empty(void)
{
    char *b = B();
    b[0] = '\0';
    CHECK_INT(my_strlcat(b, "hello", 4), 5);
    CHECK_STR(b, "hel");
    CHECK(guarded(4));
    CHECK_INT(my_strlcat(b, "", 4), 3);
    CHECK_STR(b, "hel");
}
static void t_join_slashes(void)
{
    char *b = B();
    CHECK_INT(join_path(b, 16, "usr/", "bin"), 7);
    CHECK_STR(b, "usr/bin");
    b = B();
    CHECK_INT(join_path(b, 16, "", "bin"), 3);
    CHECK_STR(b, "bin");
    b = B();
    CHECK_INT(join_path(b, 16, "/", "etc"), 4);
    CHECK_STR(b, "/etc");
    b = B();
    CHECK_INT(join_path(b, 16, "a", ""), 2);
    CHECK_STR(b, "a/");
}
static void t_join_truncate(void)
{
    char *b = B();
    CHECK_INT(join_path(b, 5, "home", "user"), 9);
    CHECK_STR(b, "home");
    CHECK(guarded(5));
    b = B();
    CHECK_INT(join_path(b, 6, "home", "user"), 9);
    CHECK_STR(b, "home/");
    CHECK(guarded(6));
    b = B();
    CHECK_INT(join_path(b, 0, "home", "user"), 9);
    CHECK(guarded(0));
    b = B();
    CHECK_INT(join_path(b, 1, "home", "user"), 9);
    CHECK_STR(b, "");
    CHECK(guarded(1));
}
static void t_long(void)
{
    static char src[300];
    char *b = B();
    memset(src, 'q', 299);
    src[299] = '\0';
    CHECK_INT(my_strlcpy(b, src, 64), 299);
    CHECK_INT(strlen(b), 63);
    CHECK(guarded(64));
}

TESTS {
    VISIBLE("strlcpy fits and truncates", t_cpy),
    VISIBLE("strlcat truncates", t_cat),
    VISIBLE("join_path", t_join),
    HIDDEN("size 0", t_cpy_zero),
    HIDDEN("size 1", t_cpy_one),
    HIDDEN("exact fit and one too many", t_cpy_exact),
    HIDDEN("strlcat up to the last byte", t_cat_fit),
    HIDDEN("strlcat into a full unterminated buffer", t_cat_unterminated),
    HIDDEN("strlcat into an empty string", t_cat_empty),
    HIDDEN("join_path slashes and empties", t_join_slashes),
    HIDDEN("join_path truncation", t_join_truncate),
    HIDDEN("a long source", t_long),
} END_TESTS
