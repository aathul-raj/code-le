/* Bug: off-by-one output check (> instead of ==) writes one value past
   out_cap before reporting VM_OUTPUT_FULL. */
#include "problem.h"

int vm_run(const int32_t *code, size_t len, size_t max_steps,
           int32_t *out, size_t out_cap, size_t *out_len)
{
    int32_t st[VM_STACK_MAX];
    size_t sp = 0, pc = 0, steps = 0;

    *out_len = 0;
    for (;;) {
        int32_t op, arg = 0, a, b;
        size_t next;

        if (pc >= len)
            return VM_PC_RANGE;
        if (steps == max_steps)
            return VM_STEP_LIMIT;
        steps++;
        op = code[pc];
        if (op < OP_HALT || op > OP_PRINT)
            return VM_BAD_OPCODE;
        next = pc + 1;
        if (op == OP_PUSH || op == OP_JMP || op == OP_JZ) {
            if (pc + 1 >= len)
                return VM_PC_RANGE;
            arg = code[pc + 1];
            next = pc + 2;
        }

        switch (op) {
        case OP_HALT:
            return VM_OK;
        case OP_PUSH:
            if (sp == VM_STACK_MAX) return VM_OVERFLOW;
            st[sp++] = arg;
            break;
        case OP_ADD: case OP_SUB: case OP_MUL:
            if (sp < 2) return VM_UNDERFLOW;
            b = st[--sp];
            a = st[--sp];
            /* Compute in uint32_t, where wrapping is defined. */
            if (op == OP_ADD) st[sp++] = (int32_t)((uint32_t)a + (uint32_t)b);
            else if (op == OP_SUB) st[sp++] = (int32_t)((uint32_t)a - (uint32_t)b);
            else st[sp++] = (int32_t)((uint32_t)a * (uint32_t)b);
            break;
        case OP_DUP:
            if (sp < 1) return VM_UNDERFLOW;
            if (sp == VM_STACK_MAX) return VM_OVERFLOW;
            st[sp] = st[sp - 1];
            sp++;
            break;
        case OP_SWAP:
            if (sp < 2) return VM_UNDERFLOW;
            a = st[sp - 1]; st[sp - 1] = st[sp - 2]; st[sp - 2] = a;
            break;
        case OP_JMP:
        case OP_JZ:
            if (op == OP_JZ) {
                if (sp < 1) return VM_UNDERFLOW;
                if (st[--sp] != 0)
                    break;                      /* not taken: target never checked */
            }
            if (arg < 0 || (uint32_t)arg >= len)
                return VM_BAD_JUMP;
            next = (size_t)arg;
            break;
        case OP_PRINT:
            if (sp < 1) return VM_UNDERFLOW;
            if (*out_len > out_cap) return VM_OUTPUT_FULL;
            out[(*out_len)++] = st[--sp];
            break;
        }
        pc = next;
    }
}
