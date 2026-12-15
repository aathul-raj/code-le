#include "test.h"
#include "problem.h"

static void t_lookup(void)
{
    CHECK_STR(status_name(200), "OK");
    CHECK_STR(status_reason(404), "Not Found");
    CHECK_STR(status_reason(418), "I'm a teapot");
}
static void t_from_name(void)
{
    CHECK_INT(status_from_name("NOT_FOUND"), 404);
    CHECK_INT(status_from_name("not_found"), -1);
}
static void t_stack(void)
{
    struct stack_int s;
    int v = 0;
    stack_int_init(&s);
    CHECK_INT(stack_int_push(&s, 1), 0);
    CHECK_INT(stack_int_push(&s, 2), 0);
    CHECK_INT(stack_int_pop(&s, &v), 0);
    CHECK_INT(v, 2);
    CHECK_INT(stack_int_pop(&s, &v), 0);
    CHECK_INT(v, 1);
}
static void t_every_entry(void)
{
    /* The harness walks the same table, so every entry is checked. */
#define X(name, code, reason)                                                              \
    CHECK_MSG(status_name(code) && strcmp(status_name(code), #name) == 0,                  \
              "status_name(%d): want \"%s\"", code, #name);                                \
    CHECK_MSG(strcmp(status_reason(code), reason) == 0, "status_reason(%d): got \"%s\", want \"%s\"", \
              code, status_reason(code), reason);                                          \
    CHECK_MSG(status_from_name(#name) == code, "status_from_name(\"%s\"): got %d, want %d", #name, \
              status_from_name(#name), code);
    HTTP_STATUS_TABLE(X)
#undef X
}
static void t_count(void)
{
    size_t n = 0;
#define X(name, code, reason) n++;
    HTTP_STATUS_TABLE(X)
#undef X
    CHECK_INT(status_count(), n);
    CHECK_INT(status_count(), 36);
}
static void t_unknown(void)
{
    static const int bad[] = {0, -1, 99, 199, 203, 299, 305, 402, 417, 419, 451, 506, 600, 2147483647};
    size_t i;
    for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        CHECK_MSG(status_name(bad[i]) == NULL, "status_name(%d) should be NULL", bad[i]);
        CHECK_STR(status_reason(bad[i]), "Unknown");
    }
}
static void t_bad_names(void)
{
    CHECK_INT(status_from_name(""), -1);
    CHECK_INT(status_from_name("HTTP_OK"), -1);
    CHECK_INT(status_from_name("OK "), -1);
    CHECK_INT(status_from_name("O"), -1);
    CHECK_INT(status_from_name("NOT_FOUNDX"), -1);
    CHECK_INT(status_from_name("Not Found"), -1);
    CHECK_INT(status_from_name("404"), -1);
}
static void t_enum(void)
{
    CHECK_INT(HTTP_IM_A_TEAPOT, 418);
    CHECK_STR(status_name(HTTP_GATEWAY_TIMEOUT), "GATEWAY_TIMEOUT");
    CHECK_INT(status_from_name("VERSION_NOT_SUPPORTED"), HTTP_VERSION_NOT_SUPPORTED);
}
static void t_full_empty(void)
{
    struct stack_int s;
    int i, v = 77;
    stack_int_init(&s);
    CHECK_INT(stack_int_pop(&s, &v), -1);
    CHECK_MSG(v == 77, "pop on an empty stack changed *out");
    for (i = 0; i < STACK_CAP; i++) CHECK_INT(stack_int_push(&s, i * 10), 0);
    CHECK_INT(stack_int_push(&s, 999), -1);
    CHECK_INT(s.len, STACK_CAP);
    for (i = STACK_CAP - 1; i >= 0; i--) {
        CHECK_INT(stack_int_pop(&s, &v), 0);
        CHECK_INT(v, i * 10);
    }
    CHECK_INT(stack_int_pop(&s, &v), -1);
    CHECK_INT(v, 0);
}
static void t_dbl(void)
{
    struct stack_dbl s;
    double d = 0;
    stack_dbl_init(&s);
    CHECK_INT(stack_dbl_push(&s, 0.5), 0);
    CHECK_INT(stack_dbl_push(&s, -1e300), 0);
    CHECK_INT(stack_dbl_pop(&s, &d), 0);
    CHECK_MSG(d == -1e300, "double was converted on the way through");
    CHECK_INT(stack_dbl_pop(&s, &d), 0);
    CHECK_MSG(d == 0.5, "want 0.5");
}
static void t_str(void)
{
    struct stack_str a, b;
    const char *p = NULL, *x = "x";
    stack_str_init(&a);
    stack_str_init(&b);
    CHECK_INT(stack_str_push(&a, "a"), 0);
    CHECK_INT(stack_str_push(&a, x), 0);
    CHECK_INT(stack_str_push(&b, "only b"), 0);
    CHECK_INT(stack_str_pop(&a, &p), 0);
    CHECK_MSG(p == x, "pop should return the same pointer that was pushed");
    CHECK_INT(stack_str_pop(&b, &p), 0);
    CHECK_STR(p, "only b");
    CHECK_INT(stack_str_pop(&b, &p), -1);
    CHECK_INT(stack_str_pop(&a, &p), 0);
    CHECK_STR(p, "a");
}
static void t_reinit(void)
{
    struct stack_int s;
    int v;
    stack_int_init(&s);
    stack_int_push(&s, 5);
    stack_int_push(&s, 6);
    stack_int_init(&s);
    CHECK_INT(s.len, 0);
    CHECK_INT(stack_int_pop(&s, &v), -1);
}

TESTS {
    VISIBLE("names and reasons", t_lookup),
    VISIBLE("status_from_name", t_from_name),
    VISIBLE("int stack", t_stack),
    HIDDEN("every entry of the table", t_every_entry),
    HIDDEN("status_count", t_count),
    HIDDEN("codes not in the table", t_unknown),
    HIDDEN("names not in the table", t_bad_names),
    HIDDEN("agrees with the generated enum", t_enum),
    HIDDEN("full and empty stacks", t_full_empty),
    HIDDEN("double stack", t_dbl),
    HIDDEN("string stacks are independent", t_str),
    HIDDEN("init empties a used stack", t_reinit),
} END_TESTS
