---
title: vm_run
summary: run a tiny stack-machine bytecode with every fault checked
kind: fn
introduces: [interpreters]
reviews: [undefined-behavior, arrays, conditionals, invariants]
rating: 2300
minutes: 30
refs: [twos-complement, stdint.h]
reading:
  - { title: "Robert Nystrom: Crafting Interpreters, chapter 15: A Virtual Machine", url: "https://craftinginterpreters.com/a-virtual-machine.html" }
takeaway: "An interpreter is a loop of fetch, decode, execute over a program counter; when the code is untrusted, every operand, stack access, jump target and output write is checked before it happens, and a fuel counter bounds the run."
---

## SYNOPSIS

```c
#include "problem.h"

int vm_run(const int32_t *code, size_t len, size_t max_steps,
           int32_t *out, size_t out_cap, size_t *out_len);
```

`problem.h` (already provided, just `#include` it) defines:

```c
enum { OP_HALT, OP_PUSH, OP_ADD, OP_SUB, OP_MUL,          /* 0..4 */
       OP_DUP, OP_SWAP, OP_JMP, OP_JZ, OP_PRINT };        /* 5..9 */
enum { VM_OK, VM_UNDERFLOW, VM_OVERFLOW, VM_BAD_JUMP, VM_BAD_OPCODE,
       VM_PC_RANGE, VM_OUTPUT_FULL, VM_STEP_LIMIT };
#define VM_STACK_MAX 16
```

## DESCRIPTION

**vm_run()** executes the program *code*, an array of *len* `int32_t` words,
on a machine with a stack of at most `VM_STACK_MAX` `int32_t` values
(initially empty) and a program counter *pc* (initially 0). Values written by
`PRINT` go to `out[0]`, `out[1]`, ...; *out* has room for *out_cap* values.
**vm_run()** sets `*out_len = 0` on entry and keeps it equal to the number of
values written so far, including when it returns an error.

### Instructions

The word at *pc* is the opcode. `PUSH`, `JMP` and `JZ` take one operand, the
word at `pc + 1`; they are 2 words long, and every other instruction is 1. Unless
an instruction jumps, *pc* then advances past it.

```
HALT     return VM_OK
PUSH v   push v
ADD      pop b, pop a, push a + b       (b is the value that was on top)
SUB      pop b, pop a, push a - b
MUL      pop b, pop a, push a * b
DUP      push a copy of the top value
SWAP     exchange the top two values
JMP t    pc = t
JZ t     pop v; if v == 0, pc = t; otherwise continue with the next instruction
PRINT    pop v; out[*out_len] = v; (*out_len)++
```

`ADD`, `SUB` and `MUL` wrap modulo 2^32 in two's complement:
`INT32_MAX + 1` is `INT32_MIN`.

A jump target is a word index. It is only checked when the jump is
**taken**: a `JZ` whose value is non-zero ignores its operand. A target may
point at any word, including another instruction's operand, which is then
executed as an opcode.

### Checks, in order

Before each instruction:

1. If *pc* is not in `[0, len)`, return `VM_PC_RANGE`. (So does a program
   that runs off its end without `HALT`.)
2. If *max_steps* instructions have already been started, return
   `VM_STEP_LIMIT`. Every instruction counts as one step, `HALT` included,
   so a program that halts after exactly *max_steps* instructions succeeds.
3. If the opcode is not one of `0`-`9`, return `VM_BAD_OPCODE`.
4. If the instruction takes an operand and `pc + 1` is not in `[0, len)`,
   return `VM_PC_RANGE`.

Then, while executing it:

5. `VM_UNDERFLOW` if it needs more values than the stack holds (`ADD`,
   `SUB`, `MUL`, `SWAP` need 2; `DUP`, `JZ`, `PRINT` need 1).
6. `VM_OVERFLOW` if `PUSH` or `DUP` would make the stack exceed
   `VM_STACK_MAX` values.
7. `VM_BAD_JUMP` if a taken jump's target is outside `[0, len)`.
8. `VM_OUTPUT_FULL` if `PRINT` finds `*out_len == out_cap`.

## RETURN VALUE

`VM_OK` after `HALT`, otherwise the first error, as above.

## EXAMPLES

```
PUSH 2, PUSH 3, ADD, PRINT, HALT                     -> VM_OK, out = {5}
PUSH 10, PUSH 3, SUB, PRINT, HALT                    -> VM_OK, out = {7}
ADD, HALT                                            -> VM_UNDERFLOW
PUSH 1, JMP 0                    (max_steps = 1000)  -> VM_STEP_LIMIT
PUSH 0, JZ 99                                        -> VM_BAD_JUMP
PUSH 1, JZ 99, HALT                                  -> VM_OK (not taken)
```

## CONSTRAINTS

- Never write `out[out_cap]` or beyond, even when failing.
- Signed overflow is undefined behaviour in C; the wrapping must not rely
  on it.
- No allocation needed: the stack is 16 values.
