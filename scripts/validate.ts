// Quality gate for every problem. Run before committing new content:
//
//   npm run validate               # everything
//   npm run validate -- itoa-base  # just these slugs
//
// Per problem it checks that:
//   - the metadata, hints, refs and test counts are well formed
//   - solution.c passes every test under host gcc/clang with ASan+UBSan (catches UB the
//     wasm target would silently tolerate)
//   - solution.c passes every test under xcc, which is what users actually run
//   - wrong.c fails at least one test under xcc (so the tests have teeth)
//   - starter.c compiles under xcc and fails at least one test (it's a stub, not an answer)
import { spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, rmSync, writeFileSync, copyFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { diffOutput, parseList, parseVerdict, runTests, type RunnableProblem } from '../lib/runner/protocol';
import {
  CONTENT,
  TOPICS,
  loadProblem,
  loadRefs,
  loadSchedule,
  problemSlugs,
  type LoadedProblem,
} from './lib/content';
import { nodeRunner } from './lib/node-runner';

const HOST_CC = process.env.CC ?? 'cc';
const SAN = ['-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-g'];

const red = (s: string) => `\x1b[31m${s}\x1b[0m`;
const green = (s: string) => `\x1b[32m${s}\x1b[0m`;
const dim = (s: string) => `\x1b[2m${s}\x1b[0m`;

function checkMeta(p: LoadedProblem, refSlugs: Set<string>): string[] {
  const e: string[] = [];
  const m = p.meta;
  if (!m.title) e.push('missing title');
  if (!m.summary) e.push('missing summary');
  if (m.kind !== 'fn' && m.kind !== 'prog') e.push(`kind must be fn|prog, got ${m.kind}`);
  if (!Array.isArray(m.topics) || m.topics.length === 0) e.push('topics must be a non-empty list');
  for (const t of m.topics ?? []) if (!(TOPICS as readonly string[]).includes(t)) e.push(`unknown topic "${t}" (see TOPICS in scripts/lib/content.ts)`);
  if (![1, 2, 3, 4, 5].includes(m.difficulty)) e.push('difficulty must be 1-5');
  if (!(m.minutes >= 5 && m.minutes <= 30)) e.push('minutes must be 5-30');
  for (const r of m.refs ?? []) if (!refSlugs.has(r)) e.push(`ref "${r}" has no content/ref/${r}.md`);
  const tiers = p.hints.map((h) => h.tier).join(',');
  if (tiers !== '1,2,3') e.push(`hints must be exactly 1.md 2.md 3.md (got ${tiers || 'none'})`);
  for (const sec of ['## SYNOPSIS', '## DESCRIPTION']) if (!p.markdown.includes(sec)) e.push(`problem.md missing "${sec}"`);
  if (m.kind === 'fn' && !p.harness) e.push('fn problem needs harness.c');
  if (m.kind === 'prog' && !p.tests) e.push('prog problem needs tests.json');
  return e;
}

function checkCounts(total: number, visible: number): string[] {
  const e: string[] = [];
  if (total < 8 || total > 20) e.push(`want 8-20 tests, have ${total}`);
  if (visible < 2 || visible > 5) e.push(`want 2-5 visible tests, have ${visible}`);
  return e;
}

/** Host compiler + sanitizers. Returns failures (empty = all good). */
function hostCheck(p: LoadedProblem, src: string): string[] {
  const dir = mkdtempSync(join(tmpdir(), `codele-${p.slug}-`));
  try {
    writeFileSync(join(dir, 'solution.c'), src);
    const files = [join(dir, 'solution.c')];
    if (p.header) writeFileSync(join(dir, 'problem.h'), p.header);
    if (p.meta.kind === 'fn') {
      writeFileSync(join(dir, 'harness.c'), p.harness!);
      copyFileSync(join(CONTENT, 'harness', 'test.h'), join(dir, 'test.h'));
      files.push(join(dir, 'harness.c'));
    }
    const bin = join(dir, 'a.out');
    const cc = spawnSync(HOST_CC, ['-std=c11', '-Wall', '-Wextra', '-I', dir, ...SAN, '-o', bin, ...files], { encoding: 'utf8' });
    if (cc.status !== 0) return [`host compile failed:\n${cc.stderr}`];
    const warnings = cc.stderr.trim() ? [`host warnings:\n${cc.stderr}`] : [];

    const run = (args: string[], input: string) =>
      spawnSync(bin, args, { input, encoding: 'utf8', timeout: 10_000, env: { ...process.env, ASAN_OPTIONS: 'detect_leaks=0' } });

    const fails: string[] = [...warnings];
    if (p.meta.kind === 'prog') {
      p.tests!.forEach((t, i) => {
        const r = run(t.args ?? [], t.stdin);
        if (r.status !== 0) fails.push(`host test ${i} "${t.name}": status ${r.status} ${r.signal ?? ''}\n${r.stderr}`);
        else {
          const d = diffOutput(r.stdout, t.stdout);
          if (d) fails.push(`host test ${i} "${t.name}": ${d}`);
        }
      });
      return fails;
    }
    const tests = parseList(run(['list'], '').stdout);
    if (!tests) return [...fails, 'host: harness list failed'];
    for (const t of tests) {
      const r = run([String(t.index)], '');
      const v = parseVerdict(r.stdout);
      if (v.pass !== true) fails.push(`host test ${t.index} "${t.name}": ${v.message ?? `status ${r.status}`}\n${r.stderr.slice(0, 2000)}`);
    }
    return fails;
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

async function main() {
  const only = process.argv.slice(2).filter((a) => !a.startsWith('-'));
  const slugs = only.length ? only : problemSlugs();
  const refSlugs = new Set(loadRefs().map((r) => r.slug));
  const deps = await nodeRunner();
  let bad = 0;

  for (const slug of slugs) {
    const errs: string[] = [];
    let p: LoadedProblem;
    try {
      p = loadProblem(slug);
    } catch (e) {
      console.log(`${red('FAIL')} ${slug}: ${String(e)}`);
      bad++;
      continue;
    }
    errs.push(...checkMeta(p, refSlugs));
    const rp: RunnableProblem = { kind: p.meta.kind, harness: p.harness, header: p.header, tests: p.tests };

    const sol = await runTests(rp, p.solution, 'submit', deps);
    if (!sol.compile.ok) errs.push(`xcc: solution does not compile:\n${sol.compile.stderr}`);
    else {
      const visible = sol.results.filter((r) => !r.hidden).length;
      errs.push(...checkCounts(sol.total, visible));
      for (const r of sol.results)
        if (r.verdict !== 'pass') errs.push(`xcc: solution ${r.verdict} on "${r.name}": ${r.message ?? ''}`);
    }
    if (sol.compile.diagnostics.some((d) => d.severity === 'warning'))
      errs.push(`xcc: solution has warnings:\n${sol.compile.stderr}`);

    const wrong = await runTests(rp, p.wrong, 'submit', deps);
    if (!wrong.compile.ok) errs.push(`xcc: wrong.c must compile (it should be wrong, not broken):\n${wrong.compile.stderr}`);
    else if (wrong.passed === wrong.total) errs.push('wrong.c passes every test: the tests are missing the bug it encodes');

    const starter = await runTests(rp, p.starter, 'submit', deps);
    if (!starter.compile.ok) errs.push(`xcc: starter.c must compile against the harness:\n${starter.compile.stderr}`);
    else if (starter.passed === starter.total) errs.push('starter.c passes every test');

    errs.push(...hostCheck(p, p.solution));

    if (errs.length) {
      bad++;
      console.log(`${red('FAIL')} ${slug}`);
      for (const e of errs) console.log('  - ' + e.replace(/\n/g, '\n    '));
    } else {
      console.log(
        `${green('ok')}   ${slug.padEnd(28)} ${dim(`${p.meta.kind} d${p.meta.difficulty} ${sol.total} tests, wrong.c fails ${wrong.total - wrong.passed}`)}`,
      );
    }
  }

  if (!only.length && existsSync(join(CONTENT, 'schedule.json'))) {
    const sched = loadSchedule();
    const all = new Set(problemSlugs());
    const missing = sched.order.filter((s) => !all.has(s));
    const dupes = sched.order.filter((s, i) => sched.order.indexOf(s) !== i);
    const unscheduled = [...all].filter((s) => !sched.order.includes(s));
    if (missing.length) { bad++; console.log(red(`schedule.json references missing problems: ${missing.join(', ')}`)); }
    if (dupes.length) { bad++; console.log(red(`schedule.json has duplicates: ${dupes.join(', ')}`)); }
    if (unscheduled.length) console.log(dim(`not in schedule.json yet: ${unscheduled.join(', ')}`));
  }

  console.log(bad ? red(`\n${bad} problem(s) need work`) : green(`\nall ${slugs.length} problem(s) valid`));
  process.exit(bad ? 1 : 0);
}

await main();
