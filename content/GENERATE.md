# Authoring code-le problems

This file is the spec for writing new problems, whether by hand or by asking
Claude Code (a prompt is at the bottom). Read it fully before writing anything.

## What a good problem is

code-le exists so developers keep their own C skills sharp. A good daily
problem:

- **takes a competent C programmer 10-30 minutes.** That's someone who knows
  pointers and the standard library but hasn't seen this exact problem. If you
  think it needs more than 30, cut scope.
- **has one core idea** to work out (a bit trick, an invariant, a state
  machine, an encoding rule) and **at least one sneaky edge case** the hidden
  tests punish: the INT64_MIN, the empty input, the exact-fit buffer, the
  overlapping memmove.
- **is interesting.** Prefer things real systems do (encodings, allocators,
  parsers, Unix tools, checksums, small interpreters) over textbook puzzles
  and contest tricks. "Implement X that Y uses" beats "find the k-th Z".
- **is self-contained offline.** The statement plus hints plus linked ref pages
  must contain everything needed, including man-page details, the encoding
  spec, and the math. Assume the solver has no internet.
- **is not frustrating.** The spec is precise and unambiguous, and every rule
  the hidden tests check is stated in the DESCRIPTION. Tests punish sloppy
  thinking, not unstated requirements.

Difficulty labels (1-5) are relative to that 10-30 minute band:

| d | feel | example |
|---|------|---------|
| 1 | warm-up, one idea, 10 min | count set bits, reverse a string in place |
| 2 | one idea plus a real edge case | itoa_base (INT64_MIN) |
| 3 | two interacting ideas or careful formatting | hexdump -C with squeezing |
| 4 | a small design: invariants or a state machine | ring buffer with overwrite, INI parser |
| 5 | the hardest thing that still fits in 30 min | tiny regex matcher, LRU cache |

Aim for a spread of roughly d1: 10%, d2: 30%, d3: 35%, d4: 20%, d5: 5%.

## Layout

```
content/problems/<slug>/          slug = kebab-case, e.g. utf8-decode
  problem.md     frontmatter + man-page body
  starter.c      what the editor opens with. Must compile; must NOT pass.
  solution.c     reference solution, idiomatic and commented where clever
  wrong.c        a *plausible* buggy solution. Must compile; must FAIL >= 1 test.
  harness.c      (kind: fn)   tests calling the user's function
  problem.h      (optional)   shared types/prototypes, #included by both sides
  tests.json     (kind: prog) [{name, stdin, stdout, hidden, args?}]
  hints/1.md     "# nudge": the smallest push in the right direction
  hints/2.md     "# concepts": the background knowledge, explained fully
  hints/3.md     "# approach": pseudocode or a plan, short of a full solution
```

### problem.md

```markdown
---
title: itoa_base             # the function or program name
summary: format a 64-bit integer in any base from 2 to 36   # lowercase, no period
kind: fn                     # fn | prog
topics: [integers, strings]  # from TOPICS in scripts/lib/content.ts
difficulty: 2                # 1-5
minutes: 15                  # honest estimate, 5-30
refs: [twos-complement, ascii]   # content/ref/<slug>.md pages
---

## SYNOPSIS          (required) the exact prototype(s) in a ```c block
## DESCRIPTION       (required) the full contract. Bold function names, italic params.
## RETURN VALUE      (fn, if it returns something)
## EXAMPLES          concrete input -> output pairs
## CONSTRAINTS       limits, banned functions, complexity expectations
## NOTES             optional nudge-free remarks
```

Write it like a man page: terse, exact, second person, no fluff, no emoji.

### Function problems (kind: fn), about 80% of the set

- The user writes `solution.c` defining the function(s) in SYNOPSIS.
- `harness.c` must `#include "test.h"`, declare the prototypes (or include
  `problem.h`), define `static void` test functions, and end with:

```c
TESTS {
    VISIBLE("short descriptive name", t_fn),
    HIDDEN("what it checks", t_other),
} END_TESTS
```

- Assertion macros (see `content/harness/test.h`): `CHECK(cond)`,
  `CHECK_MSG(cond, fmt, ...)`, `CHECK_INT`, `CHECK_UINT`, `CHECK_DBL(g, w, eps)`,
  `CHECK_STR` (NULL-safe, escapes output), `CHECK_MEM(got, want, n)`. Each one
  returns from the test on its first failure.
- Use canary bytes or guard regions to catch writes out of bounds (see
  itoa-base). The wasm target has no ASan, so the harness is your sanitizer.
- Each test runs in its own process, so crashes are isolated, and so is
  static state.

### Program problems (kind: prog), about 20%

- The user writes a complete program with `main`. Tests feed `stdin` and
  compare `stdout` after normalisation (trailing whitespace on each line and
  trailing newlines are ignored). An exit status other than 0 is a crash.
- **Expected outputs must come from a trusted source**, not from your own
  solution.c. Use a real Unix tool where one exists (see hexdump: outputs from
  `hexdump -C`), or derive them by hand and reason through each one. Don't
  "bless" whatever your solution prints.
- stdin is UTF-8 text in JSON. `\u0000`-style escapes work for control bytes.

### Tests

- **8-20 tests, 2-5 visible.** Visible tests show the full failure message and
  the user's printed output. Hidden tests show only the name and verdict, so
  **give hidden tests descriptive names** ("cap too small", "overlapping
  regions"). The name is the only clue the user gets.
- Cover: the examples from the statement (visible), the boundaries (empty,
  zero, one, max, exact fit), the sneaky case(s), and a larger randomized or
  stress case for correctness, not speed. Every test must finish in well
  under 2 seconds on wasm.
- `wrong.c` should encode the *most likely* real mistake. The validator
  requires it to fail.

### Hints

Three tiers, each **self-contained offline**:

1. **nudge**: two or three sentences. Point at the core idea or the trap
   without giving the method away.
2. **concepts**: teach the background properly. Explain the encoding, include
   the man page's important bits, and cover the C semantics (UB, promotions,
   aliasing) the problem relies on. Include small code idioms. This is where
   someone who has never met the concept learns it.
3. **approach**: a plan in pseudocode. It should leave the solver typing for
   10 minutes, not copy-pasting.

### Ref pages (`content/ref/<slug>.md`)

Shared reference pages linked from `refs:`, styled like man pages. Title them
with a man section, e.g. `utf-8(7)`, `strtol(3)`, `stdint.h(0p)`. **Before
creating one, check whether it already exists.** If it does, reuse it, and
extend it only if something is missing. Frontmatter is `title` and `summary`.
Ref pages are reference material, not hints, so they must not hint at any
specific problem.

## Portability rules (important)

Code runs on **xcc compiling to 32-bit WebAssembly**: `int`, `long` and
pointers are 32 bits, `long long` is 64. The validator also runs your solution
under the host compiler (64-bit, ASan+UBSan). So:

- Use `<stdint.h>` types whenever width matters. Never rely on
  `sizeof(long)`.
- Stick to C11, `<stdio.h> <stdlib.h> <string.h> <stdint.h> <stddef.h>
  <ctype.h> <limits.h> <stdbool.h> <math.h> <assert.h> <stdarg.h>`.
  No POSIX-only headers, threads, signals, or files other than stdin/stdout.
- No VLAs in harness code. Avoid exotic features (`_Generic`, complex numbers,
  bitfields with weird widths). If xcc rejects something, the validator will
  tell you.
- Floating-point: compare with `CHECK_DBL` and a sane epsilon. Don't depend on
  printf `%g` rounding behaviour between libcs.
- solution.c must compile with zero warnings under both compilers.
- The wasm stack is 1 MiB (set in lib/runner/core.ts). Deep recursion on big inputs
  still overflows it, which is useful when a test should punish recursion.
- **Keep big buffers off the static data segment.** A multi-MB `static` array in a
  harness makes xcc take tens of seconds to compile. `malloc` them on first use.
- xcc's constant folder evaluates comparisons of two 64-bit *constant expressions*
  wrongly, e.g. `(INT64_MIN) < 0` folds to 0. Comparisons involving variables are
  fine. Don't write tests or solutions that depend on folding such expressions.
- The sysroot headers are patched by scripts/pack-sysroot.mjs: correct
  `INT*_MIN`/`*LONG_MIN` spellings, plus the `INT64_C`/`UINT64_C` macro family.

## Validate

```
npm run validate -- <slug> [<slug> ...]
```

This must print `ok` for every problem you touch. Then run `npm run schedule`
(add `-- --dry` to preview it), which appends new problems to
`content/schedule.json` following the rules below.

## Scheduling

`content/schedule.json` is `{ "epoch": "YYYY-MM-DD", "order": [slugs...] }`.
Day N (0-based, counting local calendar days since epoch) is `order[N]`.
**Only ever append to `order`.** Reordering or removing released entries
changes past days for every user. When ordering new problems:

- don't repeat the same primary topic within 3 days
- follow a weekday curve: Mon/Tue easier (d1-2), Wed/Thu medium (d3),
  Fri/Sat hardest (d4-5), Sun anything. The site shows a banner when fewer
  than 14 unreleased problems remain.

## Prompt for generating more with Claude Code

> Read content/GENERATE.md and the two exemplars (content/problems/itoa-base,
> content/problems/hexdump). Then list existing slugs so you don't duplicate
> topics. Write N new code-le problems covering <areas>, following every rule
> in GENERATE.md. Run `npm run validate -- <slugs>` until all pass, then
> run `npm run schedule` to append them to content/schedule.json.
