// Scaffolds content/problems/<slug>/ with every required file stubbed.
//   npm run new-problem -- <slug> [--prog]
import { existsSync, mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { PROBLEMS_DIR } from './lib/content';

const args = process.argv.slice(2);
const slug = args.find((a) => !a.startsWith('-'));
const prog = args.includes('--prog');
if (!slug || !/^[a-z0-9]+(-[a-z0-9]+)*$/.test(slug)) {
  console.error('usage: npm run new-problem -- <kebab-slug> [--prog]');
  process.exit(1);
}
const dir = join(PROBLEMS_DIR, slug);
if (existsSync(dir)) {
  console.error(`${dir} already exists`);
  process.exit(1);
}
const fn = slug.replace(/-/g, '_');
const files: Record<string, string> = {
  'problem.md': `---
title: ${fn}
summary: TODO one-line lowercase summary
kind: ${prog ? 'prog' : 'fn'}
topics: [TODO]
difficulty: 3
minutes: 20
refs: []
---

## SYNOPSIS

\`\`\`${prog ? '' : 'c'}
${prog ? `${slug} < input` : `int ${fn}(const char *s);`}
\`\`\`

## DESCRIPTION

TODO: the full contract. Every rule the hidden tests check must be stated here.

## EXAMPLES

\`\`\`
TODO
\`\`\`

## CONSTRAINTS

- TODO
`,
  'starter.c': prog
    ? '#include <stdio.h>\n\nint main(void)\n{\n    /* your code here */\n    return 0;\n}\n'
    : `#include <stddef.h>\n\nint ${fn}(const char *s)\n{\n    /* your code here */\n    (void)s;\n    return -1;\n}\n`,
  'solution.c': '/* TODO reference solution */\n',
  'wrong.c': '/* TODO the most plausible buggy solution; must compile and fail >= 1 test */\n',
  'hints/1.md': '# nudge\n\nTODO\n',
  'hints/2.md': '# concepts\n\nTODO: teach the background fully. It must work offline.\n',
  'hints/3.md': '# approach\n\nTODO: a plan in pseudocode, not pasteable code.\n',
};
if (prog) files['tests.json'] = JSON.stringify([{ name: 'TODO', stdin: '', stdout: '', hidden: false }], null, 2) + '\n';
else
  files['harness.c'] = `#include "test.h"

int ${fn}(const char *s);

static void t_example(void) { CHECK_INT(${fn}("TODO"), 0); }

TESTS {
    VISIBLE("example from the statement", t_example),
} END_TESTS
`;
for (const [rel, text] of Object.entries(files)) {
  mkdirSync(join(dir, rel, '..'), { recursive: true });
  writeFileSync(join(dir, rel), text);
}
console.log(`created ${dir}\nnext: fill it in (see content/GENERATE.md), then npm run validate -- ${slug}`);
