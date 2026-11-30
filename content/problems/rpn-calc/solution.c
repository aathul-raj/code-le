#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAXSTACK 600

/* Parse a whole token as an int64_t literal. Returns 1 on success. */
static int parse_int(const char *s, int64_t *out)
{
    int neg = 0;
    uint64_t mag = 0, limit;

    if (*s == '+' || *s == '-')
        neg = *s++ == '-';
    if (!*s)
        return 0;                       /* "+" or "-" alone is not a number */
    limit = neg ? (uint64_t)INT64_MAX + 1 : (uint64_t)INT64_MAX;
    for (; *s; s++) {
        unsigned d;
        if (*s < '0' || *s > '9')
            return 0;
        d = (unsigned)(*s - '0');
        if (mag > (limit - d) / 10)     /* mag * 10 + d would exceed limit */
            return 0;
        mag = mag * 10 + d;
    }
    /* Negate in unsigned space, then convert: well defined for INT64_MIN. */
    *out = neg ? (int64_t)(0 - mag) : (int64_t)mag;
    return 1;
}

static void eval(char *line)
{
    static int64_t st[MAXSTACK];   /* static: the target stack is only 8 KiB */
    int sp = 0, ntok = 0;
    char *tok;

    for (tok = strtok(line, " \t\n"); tok; tok = strtok(NULL, " \t\n")) {
        int64_t v, a, b;
        ntok++;
        if (strlen(tok) == 1 && strchr("+-*/%", tok[0])) {
            if (sp < 2) { puts("error: stack underflow"); return; }
            b = st[--sp];
            a = st[--sp];
            switch (tok[0]) {
            /* + - * in uint64_t: wraps mod 2^64, converted back as two's complement */
            case '+': v = (int64_t)((uint64_t)a + (uint64_t)b); break;
            case '-': v = (int64_t)((uint64_t)a - (uint64_t)b); break;
            case '*': v = (int64_t)((uint64_t)a * (uint64_t)b); break;
            default:
                if (b == 0) { puts("error: division by zero"); return; }
                if (b == -1)    /* a / -1 == -a, a % -1 == 0; avoids INT64_MIN / -1 */
                    v = tok[0] == '/' ? (int64_t)(0 - (uint64_t)a) : 0;
                else
                    v = tok[0] == '/' ? a / b : a % b;
            }
            st[sp++] = v;
        } else if (strcmp(tok, "dup") == 0) {
            if (sp < 1) { puts("error: stack underflow"); return; }
            st[sp] = st[sp - 1];
            sp++;
        } else if (strcmp(tok, "swap") == 0) {
            if (sp < 2) { puts("error: stack underflow"); return; }
            v = st[sp - 1]; st[sp - 1] = st[sp - 2]; st[sp - 2] = v;
        } else if (strcmp(tok, "drop") == 0) {
            if (sp < 1) { puts("error: stack underflow"); return; }
            sp--;
        } else if (parse_int(tok, &v)) {
            st[sp++] = v;
        } else {
            printf("error: bad token %s\n", tok);
            return;
        }
    }
    if (ntok == 0)
        return;
    if (sp != 1)
        printf("error: %d values left\n", sp);
    else
        printf("%lld\n", (long long)st[0]);
}

int main(void)
{
    static char line[1100];

    /* Lines are at most 1000 bytes, so one fgets reads a whole line. */
    while (fgets(line, sizeof line, stdin))
        eval(line);
    return 0;
}
