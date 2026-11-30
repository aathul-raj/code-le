#ifndef STACK_VM_H
#define STACK_VM_H

#include <stddef.h>
#include <stdint.h>

/* Opcodes. PUSH, JMP and JZ are followed by one operand word. */
enum {
    OP_HALT  = 0,   /* stop: return VM_OK */
    OP_PUSH  = 1,   /* PUSH v: push v */
    OP_ADD   = 2,   /* pop b, pop a, push a + b */
    OP_SUB   = 3,   /* pop b, pop a, push a - b */
    OP_MUL   = 4,   /* pop b, pop a, push a * b */
    OP_DUP   = 5,   /* push a copy of the top */
    OP_SWAP  = 6,   /* exchange the top two values */
    OP_JMP   = 7,   /* JMP t: pc = t */
    OP_JZ    = 8,   /* JZ t: pop v; if v == 0, pc = t */
    OP_PRINT = 9    /* pop v, append it to the output */
};

/* Results. */
enum {
    VM_OK = 0,
    VM_UNDERFLOW,    /* an instruction needs more values than the stack has */
    VM_OVERFLOW,     /* a push onto a stack already holding VM_STACK_MAX values */
    VM_BAD_JUMP,     /* a taken jump to a target outside [0, len) */
    VM_BAD_OPCODE,   /* the word at pc is not an opcode */
    VM_PC_RANGE,     /* pc is outside [0, len), or an operand is missing */
    VM_OUTPUT_FULL,  /* PRINT when out_cap values were already written */
    VM_STEP_LIMIT    /* max_steps instructions were started without halting */
};

#define VM_STACK_MAX 16

int vm_run(const int32_t *code, size_t len, size_t max_steps,
           int32_t *out, size_t out_cap, size_t *out_len);

#endif
