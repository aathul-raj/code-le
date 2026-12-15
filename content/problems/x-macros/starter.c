#include <string.h>
#include "problem.h"

/* Part 1: generate these from HTTP_STATUS_TABLE. */

const char *status_name(int code)
{
    (void)code;
    return NULL;
}

const char *status_reason(int code)
{
    (void)code;
    return "Unknown";
}

int status_from_name(const char *name)
{
    (void)name;
    return -1;
}

size_t status_count(void)
{
    return 0;
}

/* Part 2: replace these nine stubs with one DEFINE_STACK(NAME, T) macro,
   expanded three times. */

void stack_int_init(struct stack_int *s) { (void)s; }
int  stack_int_push(struct stack_int *s, int v) { (void)s; (void)v; return -1; }
int  stack_int_pop(struct stack_int *s, int *out) { (void)s; (void)out; return -1; }

void stack_dbl_init(struct stack_dbl *s) { (void)s; }
int  stack_dbl_push(struct stack_dbl *s, double v) { (void)s; (void)v; return -1; }
int  stack_dbl_pop(struct stack_dbl *s, double *out) { (void)s; (void)out; return -1; }

void stack_str_init(struct stack_str *s) { (void)s; }
int  stack_str_push(struct stack_str *s, const char *v) { (void)s; (void)v; return -1; }
int  stack_str_pop(struct stack_str *s, const char **out) { (void)s; (void)out; return -1; }
