### Programs that run programs

An **interpreter** executes a program represented as data. Most real ones
(CPython, Lua, the JVM before its JIT compiler kicks in) first translate
source code into **bytecode**: a compact array of simple instructions for an imaginary
machine, the **virtual machine**. Then a loop runs it:

```
pc = 0
loop:
    fetch:    op = code[pc]
    decode:   which instruction? does it have an operand?
    execute:  do it; set pc to the next instruction (or a jump target)
```

A **stack machine** keeps intermediate values on a stack instead of in named
registers. `2 * (3 + 4)` becomes `PUSH 2, PUSH 3, PUSH 4, ADD, MUL`: each
operator pops its operands and pushes its result. The compiler is simple, the
code is compact, and the interpreter is a `switch` in a loop.

### Worked example: a counting machine

A related task: an accumulator machine with one register and four
instructions, run until `HALT`.

```c
enum { LOAD, DEC, JNZ, HALT };          /* LOAD n, DEC, JNZ target, HALT */

int run(const int *code, int len)
{
    int pc = 0, acc = 0;
    for (;;) {
        if (pc < 0 || pc >= len)
            return -1;                  /* ran off the program */
        int next = pc + 1;              /* default: fall through */
        switch (code[pc]) {
        case LOAD:
            if (pc + 1 >= len) return -1;   /* operand must exist */
            acc = code[pc + 1];
            next = pc + 2;
            break;
        case DEC:
            acc--;
            break;
        case JNZ:
            if (pc + 1 >= len) return -1;
            if (acc != 0) next = code[pc + 1];
            else next = pc + 2;
            break;
        case HALT:
            return acc;
        default:
            return -1;                  /* not an instruction */
        }
        pc = next;
    }
}

/* LOAD 3; loop: DEC; JNZ loop; HALT   ->  code = {LOAD, 3, DEC, JNZ, 2, HALT} */
```

Computing `next` up front keeps jumps simple: a taken jump overwrites
`next`, and everything else falls through.

### Untrusted code: check before every access

That machine trusts its program more than a real VM can: `LOAD 5; JNZ 0`
loops forever, and the arithmetic can overflow. A VM that runs code it didn't
write (a browser, a database, a kernel) must survive **any** byte sequence.
So every instruction validates first, then acts:

- **Operands**: an instruction's operand must be inside the code.
- **Stack**: popping *k* values needs at least *k* on the stack, and pushing
  needs room. Check before the access, never after.
- **Jump targets**: inside the code, and not negative.
- **Arithmetic**: no undefined behaviour. For wrapping 32-bit arithmetic,
  compute in `uint32_t`, where wrapping is defined, then convert back.
  Division needs its own two checks: by zero, and `INT32_MIN / -1`.
- **Fuel**: a step counter bounds the run, so `JMP 0` can't hang the host.
- **Output**: writes into a caller's buffer respect its capacity.

The order of checks is part of the specification. Two VMs that check in
different orders report different errors for the same broken program, so
read the problem's numbered list carefully and do the checks exactly there.
