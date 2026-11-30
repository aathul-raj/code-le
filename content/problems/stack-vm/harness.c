#include "test.h"
#include "problem.h"

/* Output area with canaries after out_cap catches writes past the end. */
#define AREA 40
#define CANARY 0x5a5a5a5a
static int32_t out[AREA];
static size_t out_len;

#define N(a) (sizeof(a) / sizeof((a)[0]))

static int run(const int32_t *code, size_t len, size_t steps, size_t cap)
{
    size_t i;
    (void)codele_quote;   /* test.h helper unused here; silences -Wunused-function */
    for (i = 0; i < AREA; i++) out[i] = CANARY;
    out_len = 12345;    /* vm_run must reset it */
    return vm_run(code, len, steps, out, cap, &out_len);
}

static int canary_ok(size_t cap)
{
    size_t i;
    for (i = cap; i < AREA; i++)
        if (out[i] != CANARY) return 0;
    return 1;
}

static const char *const names[] = {
    "VM_OK", "VM_UNDERFLOW", "VM_OVERFLOW", "VM_BAD_JUMP", "VM_BAD_OPCODE",
    "VM_PC_RANGE", "VM_OUTPUT_FULL", "VM_STEP_LIMIT",
};
static const char *name(int r) { return r >= 0 && r <= VM_STEP_LIMIT ? names[r] : "(not a VM_ code)"; }

#define CHECK_RC(got, want)                                                  \
    do {                                                                     \
        int g__ = (got), w__ = (want);                                       \
        CHECK_MSG(g__ == w__, "returned %s (%d), want %s", name(g__), g__, name(w__)); \
    } while (0)

static void t_add(void)
{
    static const int32_t p[] = { OP_PUSH, 2, OP_PUSH, 3, OP_ADD, OP_PRINT, OP_HALT };
    CHECK_RC(run(p, N(p), 100, 8), VM_OK);
    CHECK_UINT(out_len, 1);
    CHECK_INT(out[0], 5);
}

static void t_sub_order(void)
{
    static const int32_t p[] = { OP_PUSH, 10, OP_PUSH, 3, OP_SUB, OP_PRINT,
                                 OP_PUSH, 6, OP_PUSH, -7, OP_MUL, OP_PRINT, OP_HALT };
    CHECK_RC(run(p, N(p), 100, 8), VM_OK);
    CHECK_UINT(out_len, 2);
    CHECK_INT(out[0], 7);
    CHECK_INT(out[1], -42);
    {
        static const int32_t q[] = { OP_PUSH, 1, OP_PUSH, 2, OP_SWAP, OP_PRINT, OP_PRINT, OP_HALT };
        CHECK_RC(run(q, N(q), 100, 8), VM_OK);
        CHECK_UINT(out_len, 2);
        CHECK_INT(out[0], 1);
        CHECK_INT(out[1], 2);
    }
}

/* PUSH 3; loop: DUP PRINT PUSH 1 SUB DUP JZ end JMP loop; end: HALT */
static const int32_t countdown[] = {
    OP_PUSH, 3,                         /* 0 */
    OP_DUP, OP_PRINT,                   /* 2 */
    OP_PUSH, 1, OP_SUB,                 /* 4 */
    OP_DUP, OP_JZ, 13,                  /* 7 */
    OP_JMP, 2,                          /* 10 */
    OP_HALT,                            /* 12 */
    OP_HALT,                            /* 13 */
};

static void t_loop(void)
{
    CHECK_RC(run(countdown, N(countdown), 1000, 8), VM_OK);
    CHECK_UINT(out_len, 3);
    CHECK_INT(out[0], 3);
    CHECK_INT(out[1], 2);
    CHECK_INT(out[2], 1);
}

static void t_underflow(void)
{
    static const int32_t p1[] = { OP_ADD, OP_HALT };
    static const int32_t p2[] = { OP_PUSH, 1, OP_SUB, OP_HALT };
    static const int32_t p3[] = { OP_PRINT, OP_HALT };
    static const int32_t p4[] = { OP_DUP, OP_HALT };
    static const int32_t p5[] = { OP_PUSH, 1, OP_SWAP, OP_HALT };
    static const int32_t p6[] = { OP_JZ, 0, OP_HALT };
    CHECK_RC(run(p1, N(p1), 100, 8), VM_UNDERFLOW);
    CHECK_RC(run(p2, N(p2), 100, 8), VM_UNDERFLOW);
    CHECK_RC(run(p3, N(p3), 100, 8), VM_UNDERFLOW);
    CHECK_RC(run(p4, N(p4), 100, 8), VM_UNDERFLOW);
    CHECK_RC(run(p5, N(p5), 100, 8), VM_UNDERFLOW);
    CHECK_RC(run(p6, N(p6), 100, 8), VM_UNDERFLOW);
}

static void t_full_stack_ok(void)
{
    int32_t p[2 * VM_STACK_MAX + 16 + 1];
    size_t n = 0, i;
    for (i = 0; i < VM_STACK_MAX; i++) { p[n++] = OP_PUSH; p[n++] = (int32_t)i * 10; }
    for (i = 0; i < VM_STACK_MAX; i++) p[n++] = OP_PRINT;
    p[n++] = OP_HALT;
    CHECK_RC(run(p, n, 1000, 32), VM_OK);
    CHECK_UINT(out_len, VM_STACK_MAX);
    CHECK_INT(out[0], 150);
    CHECK_INT(out[15], 0);
}

static void t_overflow(void)
{
    int32_t p[2 * (VM_STACK_MAX + 1) + 1];
    size_t n = 0, i;
    for (i = 0; i <= VM_STACK_MAX; i++) { p[n++] = OP_PUSH; p[n++] = 1; }
    p[n++] = OP_HALT;
    CHECK_RC(run(p, n, 1000, 8), VM_OVERFLOW);
}

static void t_dup_overflow(void)
{
    /* PUSH 1, then DUP forever: the 16th DUP overflows. */
    static const int32_t p[] = { OP_PUSH, 1, OP_DUP, OP_JMP, 2 };
    CHECK_RC(run(p, N(p), 1000, 8), VM_OVERFLOW);
}

static void t_bad_jump(void)
{
    static const int32_t p1[] = { OP_JMP, 3, OP_HALT };         /* len 3: target 3 is out */
    static const int32_t p2[] = { OP_JMP, -1, OP_HALT };
    static const int32_t p3[] = { OP_JMP, 2, OP_HALT };         /* last word: fine */
    static const int32_t p4[] = { OP_PUSH, 0, OP_JZ, 99 };
    static const int32_t p5[] = { OP_JMP, INT32_MIN, OP_HALT };
    CHECK_RC(run(p1, N(p1), 100, 8), VM_BAD_JUMP);
    CHECK_RC(run(p2, N(p2), 100, 8), VM_BAD_JUMP);
    CHECK_RC(run(p3, N(p3), 100, 8), VM_OK);
    CHECK_RC(run(p4, N(p4), 100, 8), VM_BAD_JUMP);
    CHECK_RC(run(p5, N(p5), 100, 8), VM_BAD_JUMP);
}

static void t_jz_not_taken(void)
{
    static const int32_t p[] = { OP_PUSH, 7, OP_JZ, 99, OP_PUSH, -1, OP_JZ, -5, OP_HALT };
    CHECK_RC(run(p, N(p), 100, 8), VM_OK);
}

static void t_jz_pops(void)
{
    /* PUSH 5, PUSH 1, JZ (not taken) leaves {5}; PUSH 0, JZ (taken) to 9 leaves {5}. */
    static const int32_t p[] = { OP_PUSH, 5, OP_PUSH, 1, OP_JZ, 0,
                                 OP_PUSH, 0, OP_JZ, 11, OP_HALT,
                                 OP_PRINT, OP_PRINT, OP_HALT };
    CHECK_RC(run(p, N(p), 100, 8), VM_UNDERFLOW);
    CHECK_UINT(out_len, 1);
    CHECK_INT(out[0], 5);
}

static void t_run_off_end(void)
{
    static const int32_t p[] = { OP_PUSH, 4, OP_PRINT };
    CHECK_RC(run(p, N(p), 100, 8), VM_PC_RANGE);
    CHECK_UINT(out_len, 1);
    CHECK_INT(out[0], 4);
}

static void t_empty_program(void)
{
    CHECK_RC(run(countdown, 0, 100, 8), VM_PC_RANGE);
    CHECK_UINT(out_len, 0);
}

static void t_missing_operand(void)
{
    static const int32_t p1[] = { OP_PUSH };
    static const int32_t p2[] = { OP_PUSH, 1, OP_JMP };
    static const int32_t p3[] = { OP_PUSH, 0, OP_JZ };
    CHECK_RC(run(p1, N(p1), 100, 8), VM_PC_RANGE);
    CHECK_RC(run(p2, N(p2), 100, 8), VM_PC_RANGE);
    CHECK_RC(run(p3, N(p3), 100, 8), VM_PC_RANGE);
}

static void t_bad_opcode(void)
{
    static const int32_t p1[] = { 10 };
    static const int32_t p2[] = { OP_PUSH, 1, -1 };
    static const int32_t p3[] = { OP_PUSH, 1, OP_PRINT, INT32_MAX };
    CHECK_RC(run(p1, N(p1), 100, 8), VM_BAD_OPCODE);
    CHECK_RC(run(p2, N(p2), 100, 8), VM_BAD_OPCODE);
    CHECK_RC(run(p3, N(p3), 100, 8), VM_BAD_OPCODE);
    CHECK_UINT(out_len, 1);
}

static void t_jump_into_operand(void)
{
    /* JMP 5 lands on the operand of the PUSH at 4; that word is 9 = PRINT. */
    static const int32_t p[] = { OP_PUSH, 4, OP_JMP, 5, OP_PUSH, OP_PRINT, OP_HALT };
    CHECK_RC(run(p, N(p), 100, 8), VM_OK);
    CHECK_UINT(out_len, 1);
    CHECK_INT(out[0], 4);
}

static void t_step_limit(void)
{
    static const int32_t p[] = { OP_PUSH, 1, OP_JZ, 0, OP_JMP, 0 };
    CHECK_RC(run(p, N(p), 10000, 8), VM_STEP_LIMIT);
    CHECK_RC(run(countdown, N(countdown), 0, 8), VM_STEP_LIMIT);
    CHECK_UINT(out_len, 0);
}

static void t_step_exact(void)
{
    /* countdown executes 1 + 3 * 7 - 1 + 1 = 22 instructions, HALT included. */
    CHECK_RC(run(countdown, N(countdown), 22, 8), VM_OK);
    CHECK_UINT(out_len, 3);
    CHECK_RC(run(countdown, N(countdown), 21, 8), VM_STEP_LIMIT);
    CHECK_UINT(out_len, 3);
    {
        static const int32_t h[] = { OP_HALT };
        CHECK_RC(run(h, 1, 1, 0), VM_OK);
        CHECK_RC(run(h, 1, 0, 0), VM_STEP_LIMIT);
    }
}

static void t_output_full(void)
{
    /* Doubling forever: x = 1; loop: DUP PRINT DUP ADD JMP loop */
    static const int32_t p[] = { OP_PUSH, 1, OP_DUP, OP_PRINT, OP_DUP, OP_ADD, OP_JMP, 2 };
    CHECK_RC(run(p, N(p), 100000, 3), VM_OUTPUT_FULL);
    CHECK_UINT(out_len, 3);
    CHECK_INT(out[2], 4);
    CHECK_MSG(canary_ok(3), "wrote past out_cap=3");
    CHECK_RC(run(p, N(p), 100000, 0), VM_OUTPUT_FULL);
    CHECK_UINT(out_len, 0);
    CHECK_MSG(canary_ok(0), "wrote into a zero-capacity output");
}

static void t_wrapping_doubling(void)
{
    /* Same doubling loop: 1, 2, 4, ..., 2^30, then INT32_MIN, then 0, 0. */
    static const int32_t p[] = { OP_PUSH, 1, OP_DUP, OP_PRINT, OP_DUP, OP_ADD, OP_JMP, 2 };
    CHECK_RC(run(p, N(p), 100000, 34), VM_OUTPUT_FULL);
    CHECK_UINT(out_len, 34);
    CHECK_INT(out[30], 1 << 30);
    CHECK_INT(out[31], INT32_MIN);
    CHECK_INT(out[32], 0);
    CHECK_INT(out[33], 0);
    CHECK_MSG(canary_ok(34), "wrote past out_cap=34");
}

static void t_wrap_arith(void)
{
    static const int32_t p[] = {
        OP_PUSH, INT32_MAX, OP_PUSH, 1, OP_ADD, OP_PRINT,
        OP_PUSH, INT32_MIN, OP_PUSH, 1, OP_SUB, OP_PRINT,
        OP_PUSH, 65536, OP_PUSH, 65536, OP_MUL, OP_PRINT,
        OP_PUSH, -1, OP_PUSH, INT32_MIN, OP_MUL, OP_PRINT,
        OP_PUSH, 0, OP_PUSH, INT32_MIN, OP_SUB, OP_PRINT,
        OP_HALT,
    };
    CHECK_RC(run(p, N(p), 100, 8), VM_OK);
    CHECK_UINT(out_len, 5);
    CHECK_INT(out[0], INT32_MIN);
    CHECK_INT(out[1], INT32_MAX);
    CHECK_INT(out[2], 0);
    CHECK_INT(out[3], INT32_MIN);
    CHECK_INT(out[4], INT32_MIN);
}

TESTS {
    VISIBLE("PUSH 2, PUSH 3, ADD, PRINT", t_add),
    VISIBLE("SUB, MUL and SWAP operand order", t_sub_order),
    VISIBLE("countdown loop", t_loop),
    VISIBLE("underflow on every popping instruction", t_underflow),
    HIDDEN("exactly VM_STACK_MAX values fit", t_full_stack_ok),
    HIDDEN("17th PUSH overflows", t_overflow),
    HIDDEN("DUP overflows a full stack", t_dup_overflow),
    HIDDEN("jump targets outside [0, len)", t_bad_jump),
    HIDDEN("JZ not taken ignores a bad target", t_jz_not_taken),
    HIDDEN("JZ pops whether or not it jumps", t_jz_pops),
    HIDDEN("running off the end without HALT", t_run_off_end),
    HIDDEN("empty program", t_empty_program),
    HIDDEN("operand word missing at end of code", t_missing_operand),
    HIDDEN("unknown opcodes", t_bad_opcode),
    HIDDEN("jump into an operand word", t_jump_into_operand),
    HIDDEN("infinite loop hits the step limit", t_step_limit),
    HIDDEN("halting on exactly the last allowed step", t_step_exact),
    HIDDEN("output full, no write past out_cap", t_output_full),
    HIDDEN("doubling wraps to INT32_MIN then 0", t_wrapping_doubling),
    HIDDEN("wrapping ADD, SUB, MUL", t_wrap_arith),
} END_TESTS
