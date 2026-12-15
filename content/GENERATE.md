# Authoring the code-le curriculum

This is the spec for writing or changing problems, by hand or with Claude Code
(a prompt is at the bottom). Read all of it before you write anything.

## What code-le is

A gated path that takes someone from their first C program to expert-level
systems code by doing: 41 path problems in 8 stages, plus practice problems
per stage. Every path problem **introduces** one or two concepts and
**reviews** earlier ones. A path problem unlocks when the one before it is
solved. A stage's practice problems unlock when every path problem of that
stage is solved.

The structure is `content/curriculum.json`:

```json
{
  "stages": [
    { "id": "pointers", "title": "pointers", "summary": "...",
      "path": ["divmod", "trim", "next-token", "rational", "my-memmove"],
      "practice": ["url-decode", "roman-numerals", "rotate-array", "bresenham"] }
  ],
  "concepts": [
    { "id": "pointers", "name": "pointers", "mastery": "You can explain what p, *p and &x are ..." }
  ]
}
```

`mastery` is the statement shown on /progress once the concept is learned. Write
it as something the learner can now do, in the second person.

## The learning design (why the rules below exist)

- **Mastery gating.** No problem asks for anything the path hasn't taught
  yet. The validator enforces this: a path problem may only `reviews:`
  concepts introduced at an earlier step, and practice may only use concepts
  taught by the end of its stage.
- **One new idea at a time.** Each path problem introduces one concept, two
  at most, when they're inseparable (`int-types` and `conversions`). Working
  memory is the bottleneck for a novice. Everything else in the problem
  should already be familiar.
- **Worked example, then transfer.** Each path problem has a lesson
  (`lesson.md`) that teaches the new concept from scratch, including a worked
  example of a **related but different** task. The problem then asks the
  learner to transfer the idea. Never show the problem's own solution in the
  lesson.
- **Faded guidance.** Early lessons are thorough and early problems small.
  Later lessons assume more, and later problems are bigger designs. Hints
  shrink from tier to tier.
- **Retrieval and spacing.** A concept counts as *mastered* only once the
  learner has solved a later problem that reviews it. Make sure every concept
  comes back at least once after its introduction (the validator warns when
  one never does).
- **Desirable difficulty.** Hidden tests check the edge cases the
  DESCRIPTION states but doesn't spell out as examples. They punish sloppy
  thinking, never unstated requirements.
- **Elo.** Each problem has a `rating`. The learner's rating starts at 400 and
  moves by K = 80 per first solve, scored 1.0 for a clean solve, minus up to
  0.5 for hints (by deepest tier) and up to 0.2 for extra submits, capped at
  0.1 if they revealed the solution first. A clean run of the path ends near
  2400. Ratings should rise with the path, never dropping more than 150 from
  one step to the next.

## Layout

```
content/problems/<slug>/          slug = kebab-case
  problem.md     frontmatter + man-page body
  lesson.md      (path problems) the lesson, shown first on the page
  starter.c      what the editor opens with. Must compile. Must NOT pass.
  solution.c     reference solution: idiomatic, commented where clever
  wrong.c        a *plausible* buggy solution. Must compile. Must FAIL >= 1 test.
  harness.c      (kind: fn)   tests calling the learner's functions
  problem.h      (optional)   shared types/prototypes, #included by both sides
  tests.json     (kind: prog) [{name, stdin, stdout, hidden, args?}]
  hints/1.md     "# nudge": the smallest push in the right direction
  hints/2.md     "# approach": a plan in pseudocode
```

Practice problems may have a third tier (`nudge`, `concepts`, `approach`),
since they have no lesson.

### problem.md

```markdown
---
title: itoa_base             # the function or program name
summary: format a 64-bit integer in any base from 2 to 36   # lowercase, no period; quote it if it has ": "
kind: fn                     # fn | prog
introduces: [twos-complement]          # path only: 1-2 concept ids, new here
reviews: [loops, int-division, chars]  # concepts used again (all taught earlier)
rating: 1400                 # Elo, 300-3000, rising along the path
minutes: 20                  # honest estimate for someone who just read the lesson, 5-60
refs: [twos-complement, ascii]          # content/ref/<slug>.md pages
reading:                     # optional external reading, https only
  - { title: "Wikipedia: two's complement", url: "https://en.wikipedia.org/wiki/Two%27s_complement" }
takeaway: "One sentence the learner should remember."   # path only
---

## SYNOPSIS          (required) the exact prototype(s) in a ```c block
## DESCRIPTION       (required) the full contract. Bold function names, italic params.
## RETURN VALUE      (fn, if it returns something)
## EXAMPLES          concrete input -> output pairs
## CONSTRAINTS       limits, banned functions, complexity expectations
## NOTES             optional remarks that don't give the method away
```

Write it like a man page: terse, exact, second person, no fluff, no emoji.
Every rule a hidden test checks is stated here.

### lesson.md (path problems)

The page shows the lesson first, collapsed once the problem is solved, and
later problems link back to it (`/p/<slug>#lesson`) for the concepts they
review. A lesson:

- **assumes the learner has never met the concept.** Start from what they
  know from earlier steps and build the mental model: memory diagrams for
  anything about memory, tables for encodings, and the precise C rules
  (UB, promotions, aliasing) that matter.
- **has a worked example of a related task** in real, compilable C, then
  says what carries over. The problem must still require thought.
- **calls out the traps** the hidden tests will check, as general rules
  rather than as hints about this problem.
- uses `###` headings, short paragraphs and code blocks, and runs 80-200
  lines of markdown. Same voice as the man pages: plain, exact, and no
  marketing.

`reading:` links are optional extras for going deeper. The lesson alone must
be enough, because the site works offline.

### Function problems (kind: fn)

- The learner writes `solution.c` defining the function(s) in SYNOPSIS.
- `harness.c` must `#include "test.h"`, declare the prototypes (or include
  `problem.h`), define `static void` test functions, and end with:

```c
TESTS {
    VISIBLE("short descriptive name", t_fn),
    HIDDEN("what it checks", t_other),
} END_TESTS
```

- Assertion macros (`content/harness/test.h`): `CHECK(cond)`,
  `CHECK_MSG(cond, fmt, ...)`, `CHECK_INT`, `CHECK_UINT`, `CHECK_DBL(g, w, eps)`,
  `CHECK_STR` (NULL-safe, escapes output), `CHECK_MEM(got, want, n)`. Each one
  **`return`s** from the test on its first failure, so it can't be used in a helper
  that returns a value. There, call `codele_fail(__LINE__, fmt, ...)` and
  `return 0`.
- Use canary bytes or guard regions to catch out-of-bounds writes (see strlcpy).
  The wasm target has no ASan, so the harness is your sanitizer.
- To test allocation failure, declare `mem_alloc`/`mem_free` in `problem.h`
  and implement them in the harness with failure injection, live-block
  tracking and poisoning (see join-strings, split-alloc, expr-tree). Don't rely
  on `malloc` returning NULL: on wasm it practically never does.
- Each test runs in its own process, so crashes are isolated, and so is
  static state.

### Program problems (kind: prog)

- The learner writes a complete program with `main`. Tests feed `stdin` and
  compare `stdout` after normalisation (trailing whitespace on each line and
  trailing newlines are ignored). An exit status other than 0 is a crash.
- **Expected outputs must come from a trusted source**, not from your own
  solution.c: a real Unix tool where one exists, or worked out by hand.
- stdin is UTF-8 text in JSON. `\u0000`-style escapes work for control bytes.

### Tests

- **8-20 tests, 1-5 visible** (a problem rated 500 or below may have fewer
  tests). Visible tests show the full failure message and output. Hidden
  tests show only their name and verdict, so **give them descriptive names**:
  the name is the learner's only clue.
- Cover the examples from the statement (visible), the boundaries (empty, zero,
  one, max, exact fit), the sneaky cases, and a larger randomized or stress
  case. Every test must finish well under 2 seconds on wasm.
- `wrong.c` encodes the *most likely* real mistake, preferably the one the
  lesson warns about.

### Hints

Hints are hidden until asked for, open in order, and cost rating, so they're
for when the learner is stuck, not for teaching (the lesson does that):

1. **nudge**: two to four sentences pointing at the core idea or the trap,
   without the method.
2. **approach**: a plan in pseudocode that leaves the learner typing for 10
   minutes, not copy-pasting.

### Ref pages (`content/ref/<slug>.md`)

Shared man-style reference pages linked from `refs:`, titled with a man
section, e.g. `utf-8(7)`, `strtol(3)`, `stdint.h(0p)`. **Check whether one
exists before creating it.** Ref pages are reference material, so they must
not hint at any specific problem.

## Portability rules (important)

Code runs on **xcc compiling to 32-bit WebAssembly**: `int`, `long` and
pointers are 32 bits, and `long long` is 64. The validator also runs the solution
under the host compiler (64-bit, ASan+UBSan). So:

- Use `<stdint.h>` types whenever width matters. Never rely on `sizeof(long)`.
- `char` is signed. Shift counts are reduced mod the width (`x << 32` on a
  32-bit value gives `x`), so an int-promoted byte shifted by 56 is silently
  wrong rather than trapping.
- Stick to C11, `<stdio.h> <stdlib.h> <string.h> <stdint.h> <stddef.h>
  <ctype.h> <limits.h> <stdbool.h> <math.h> <assert.h> <stdarg.h>`.
  No POSIX-only headers, threads, signals, or files other than stdin/stdout.
- No VLAs in harness code. Avoid exotic features (`_Generic`, complex numbers,
  odd bitfields). If xcc rejects something, the validator will tell you.
- Floating-point: compare with `CHECK_DBL` and a sane epsilon.
- solution.c must compile with zero warnings under both compilers.
- The wasm stack is 1 MiB (set in lib/runner/core.ts).
- **Keep big buffers off the static data segment.** A multi-MB `static` array in a
  harness makes xcc take tens of seconds to compile. `malloc` them on first use.
- xcc's constant folder evaluates comparisons of two 64-bit *constant expressions*
  wrongly, e.g. `(INT64_MIN) < 0` folds to 0. Comparisons involving variables are
  fine.
- The sysroot headers are patched by scripts/pack-sysroot.mjs: correct
  `INT*_MIN`/`*LONG_MIN` spellings, plus the `INT64_C`/`UINT64_C` family.

## Validate

```
npm run validate -- --meta            # frontmatter and curriculum only (fast)
npm run validate -- <slug> [<slug>]   # compile and test these problems
npm run validate                      # everything (about 15 s per problem)
```

The curriculum check fails if a listed slug is missing or duplicated, a
concept is never introduced or introduced twice, a review comes before the
concept's introduction, a path problem lacks `lesson.md`, `introduces` or
`takeaway`, or a practice problem introduces anything. It warns about
concepts that are never reviewed again, rating drops over 150 along the path,
and problems that aren't in the curriculum.

## Prompt for extending the curriculum with Claude Code

> Read content/GENERATE.md, content/curriculum.json, and two exemplars
> (content/problems/next-token and content/problems/split-alloc). Write N new
> <path|practice> problems for stage <id> covering <concepts>, following
> every rule in GENERATE.md, and add them to curriculum.json. Run
> `npm run validate -- <slugs>` until all pass, then `npm run validate -- --meta`.
