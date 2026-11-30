/*
 * test.h - the tiny harness every code-le function problem links against.
 *
 * A harness file defines static test functions and ends with:
 *
 *     TESTS {
 *         VISIBLE("empty input", t_empty),
 *         HIDDEN("long run", t_long_run),
 *     } END_TESTS
 *
 * The binary speaks a line protocol on stdout (see lib/runner/protocol.ts):
 *   ./a list   -> "@@N <count>" then "@@L <i> <v|h> <name>" per test
 *   ./a <i>    -> user output..., then "@@P" or "@@F <message>"
 * Each test runs in a fresh process so one crash can't take down the rest.
 */
#ifndef CODELE_TEST_H
#define CODELE_TEST_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct codele_test {
    const char *name;
    void (*fn)(void);
    int hidden;
};

static int codele_failed;

static void codele_fail(int line, const char *fmt, ...) {
    va_list ap;
    if (codele_failed) return;
    codele_failed = 1;
    fflush(stdout);
    printf("\n@@F [harness.c:%d] ", line);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
}

/* Prints a string with C escapes so whitespace and control bytes are visible. */
static void codele_quote(char *dst, size_t cap, const char *s, size_t n) {
    static const char hex[] = "0123456789abcdef";
    size_t o = 0, i;
    if (cap < 8) { dst[0] = 0; return; }
    if (!s) { strcpy(dst, "NULL"); return; }
    dst[o++] = '"';
    for (i = 0; i < n && o + 6 < cap; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\n') { dst[o++] = '\\'; dst[o++] = 'n'; }
        else if (c == '\t') { dst[o++] = '\\'; dst[o++] = 't'; }
        else if (c == '"' || c == '\\') { dst[o++] = '\\'; dst[o++] = (char)c; }
        else if (c < 32 || c >= 127) {
            dst[o++] = '\\'; dst[o++] = 'x'; dst[o++] = hex[c >> 4]; dst[o++] = hex[c & 15];
        } else dst[o++] = (char)c;
    }
    if (i < n) { dst[o++] = '.'; dst[o++] = '.'; dst[o++] = '.'; }
    else dst[o++] = '"';
    dst[o] = 0;
}

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) { codele_fail(__LINE__, "expected: %s", #cond); return; } \
    } while (0)

#define CHECK_MSG(cond, ...)                                            \
    do {                                                                \
        if (!(cond)) { codele_fail(__LINE__, __VA_ARGS__); return; }    \
    } while (0)

#define CHECK_INT(got, want)                                            \
    do {                                                                \
        long long g_ = (long long)(got), w_ = (long long)(want);        \
        if (g_ != w_) {                                                 \
            codele_fail(__LINE__, "%s: got %lld, want %lld", #got, g_, w_); \
            return;                                                     \
        }                                                               \
    } while (0)

#define CHECK_UINT(got, want)                                           \
    do {                                                                \
        unsigned long long g_ = (unsigned long long)(got);              \
        unsigned long long w_ = (unsigned long long)(want);             \
        if (g_ != w_) {                                                 \
            codele_fail(__LINE__, "%s: got %llu (0x%llx), want %llu (0x%llx)", \
                        #got, g_, g_, w_, w_);                          \
            return;                                                     \
        }                                                               \
    } while (0)

#define CHECK_DBL(got, want, eps)                                       \
    do {                                                                \
        double g_ = (double)(got), w_ = (double)(want), d_ = g_ - w_;   \
        if (d_ < 0) d_ = -d_;                                           \
        if (!(d_ <= (eps))) {                                           \
            codele_fail(__LINE__, "%s: got %.9g, want %.9g", #got, g_, w_); \
            return;                                                     \
        }                                                               \
    } while (0)

#define CHECK_STR(got, want)                                            \
    do {                                                                \
        const char *g_ = (got), *w_ = (want);                           \
        if (!g_ || !w_ ? g_ != w_ : strcmp(g_, w_) != 0) {              \
            char gq_[200], wq_[200];                                    \
            codele_quote(gq_, sizeof gq_, g_, g_ ? strlen(g_) : 0);     \
            codele_quote(wq_, sizeof wq_, w_, w_ ? strlen(w_) : 0);     \
            codele_fail(__LINE__, "%s: got %s, want %s", #got, gq_, wq_); \
            return;                                                     \
        }                                                               \
    } while (0)

#define CHECK_MEM(got, want, n)                                         \
    do {                                                                \
        const unsigned char *g_ = (const unsigned char *)(got);        \
        const unsigned char *w_ = (const unsigned char *)(want);       \
        size_t n_ = (n), i_;                                            \
        for (i_ = 0; i_ < n_; i_++) if (g_[i_] != w_[i_]) break;        \
        if (i_ < n_) {                                                  \
            codele_fail(__LINE__, "%s differs at byte %zu: got 0x%02x, want 0x%02x", \
                        #got, i_, g_[i_], w_[i_]);                      \
            return;                                                     \
        }                                                               \
    } while (0)

#define VISIBLE(name, fn) { name, fn, 0 }
#define HIDDEN(name, fn) { name, fn, 1 }

#define TESTS static const struct codele_test codele_tests[] =
#define END_TESTS ;                                                     \
    int main(int argc, char **argv) {                                   \
        int n = (int)(sizeof codele_tests / sizeof codele_tests[0]), i; \
        (void)codele_quote; /* not every harness uses CHECK_STR */    \
        if (argc < 2 || strcmp(argv[1], "list") == 0) {                 \
            printf("@@N %d\n", n);                                      \
            for (i = 0; i < n; i++)                                     \
                printf("@@L %d %c %s\n", i, codele_tests[i].hidden ? 'h' : 'v', \
                       codele_tests[i].name);                           \
            return 0;                                                   \
        }                                                               \
        i = atoi(argv[1]);                                              \
        if (i < 0 || i >= n) return 2;                                  \
        codele_tests[i].fn();                                           \
        fflush(stdout);                                                 \
        if (!codele_failed) printf("\n@@P\n");                          \
        fflush(stdout);                                                 \
        return 0;                                                       \
    }

#endif
