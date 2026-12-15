// Quality gate for every problem. Run before committing new content:
//
//   npm run validate               # everything
//   npm run validate -- itoa-base  # just these slugs
//
// Per problem it checks that:
//   - the metadata, lesson, hints, refs and test counts are well formed
//   - the curriculum is consistent: every concept is introduced once, and no problem leans on a
//     concept the path hasn't taught yet
//   - solution.c passes every test under host gcc/clang with ASan+UBSan (catches UB the
//     wasm target would silently tolerate)
//   - solution.c passes every test under xcc, which is what users actually run
//   - wrong.c fails at least one test under xcc (so the tests have teeth)
//   - starter.c compiles under xcc and fails at least one test (it's a stub, not an answer)
import { spawnSync } from 'node:child_process';
import { mkdtempSync, rmSync, writeFileSync, copyFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { diffOutput, parseList, parseVerdict, runTests, type RunnableProblem } from '../lib/runner/protocol';
import { CONTENT } from './lib/content';
import { loadCurriculum, loadProblem, loadRefs, problemSlugs, type LoadedProblem } from './lib/content';
import { nodeRunner } from './lib/node-runner';

const HOST_CC = process.env.CC ?? 'cc';
const SAN = ['-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-g'];

const red = (s: string) => `\x1b[31m${s}\x1b[0m`;
const green = (s: string) => `\x1b[32m${s}\x1b[0m`;
const dim = (s: string) => `\x1b[2m${s}\x1b[0m`;

const yellow = (s: string) => `\x1b[33m${s}\x1b[0m`;

function checkMeta(p: LoadedProblem, refSlugs: Set<string>, onPath: boolean): string[] {
  const e: string[] = [];
  const m = p.meta;
  if (!m.title) e.push('missing title');
  if (!m.summary) e.push('missing summary');
  if (m.kind !== 'fn' && m.kind !== 'prog') e.push(`kind must be fn|prog, got ${m.kind}`);
  if (!(Number.isInteger(m.rating) && m.rating >= 300 && m.rating <= 3000)) e.push('rating must be an integer 300-3000');
  if (!(m.minutes >= 5 && m.minutes <= 60)) e.push('minutes must be 5-60');
  if ('topics' in m || 'difficulty' in m) e.push('topics/difficulty are gone: use rating, introduces and reviews');
  for (const r of m.refs ?? []) if (!refSlugs.has(r)) e.push(`ref "${r}" has no content/ref/${r}.md`);
  for (const r of m.reading ?? [])
    if (!r || typeof r.title !== 'string' || !/^https:\/\//.test(String(r.url))) e.push(`reading entries need a title and an https url`);
  const tiers = p.hints.map((h) => h.tier).join(',');
  if (tiers !== '1,2' && tiers !== '1,2,3') e.push(`hints must be 1.md 2.md [3.md] (got ${tiers || 'none'})`);
  for (const sec of ['## SYNOPSIS', '## DESCRIPTION']) if (!p.markdown.includes(sec)) e.push(`problem.md missing "${sec}"`);
  if (m.kind === 'fn' && !p.harness) e.push('fn problem needs harness.c');
  if (m.kind === 'prog' && !p.tests) e.push('prog problem needs tests.json');
  if (onPath) {
    if (!p.lesson?.trim()) e.push('path problems need lesson.md');
    if (!m.introduces?.length || m.introduces.length > 2) e.push('path problems introduce 1 or 2 concepts');
    if (!m.takeaway) e.push('path problems need a takeaway');
  } else if (m.introduces?.length) e.push('only path problems introduce concepts; use reviews');
  return e;
}

/** Cross-problem rules. Returns [errors, warnings]. */
function checkCurriculum(): [string[], string[]] {
  const errs: string[] = [];
  const warns: string[] = [];
  const cur = loadCurriculum();
  const all = new Set(problemSlugs());
  const conceptIds = new Set(cur.concepts.map((c) => c.id));
  const seen = new Set<string>();
  const introducedAt = new Map<string, number>(); // concept -> path step
  const reviewed = new Set<string>();
  let step = 0;
  let lastRating = 0;
  for (const st of cur.stages) {
    for (const slug of [...st.path, ...st.practice]) {
      if (!all.has(slug)) errs.push(`curriculum: stage "${st.id}" lists missing problem ${slug}`);
      if (seen.has(slug)) errs.push(`curriculum: ${slug} appears twice`);
      seen.add(slug);
    }
    for (const slug of st.path) {
      if (!all.has(slug)) continue;
      step++;
      const m = loadProblem(slug).meta;
      for (const c of m.reviews ?? []) {
        if (!introducedAt.has(c)) errs.push(`${slug} (step ${step}) reviews "${c}" before the path teaches it`);
        reviewed.add(c);
      }
      for (const c of m.introduces ?? []) {
        if (!conceptIds.has(c)) errs.push(`${slug} introduces unknown concept "${c}"`);
        if (introducedAt.has(c)) errs.push(`concept "${c}" introduced twice (${slug})`);
        introducedAt.set(c, step);
      }
      if (m.rating < lastRating - 150) warns.push(`${slug}: rating ${m.rating} drops well below the previous ${lastRating}`);
      lastRating = Math.max(lastRating, m.rating);
    }
    // Practice opens after the stage, so it may lean on anything taught so far.
    for (const slug of st.practice) {
      if (!all.has(slug)) continue;
      for (const c of loadProblem(slug).meta.reviews ?? []) {
        if (!introducedAt.has(c)) errs.push(`practice ${slug} reviews "${c}", which isn't taught by the end of stage "${st.id}"`);
        reviewed.add(c);
      }
    }
  }
  for (const c of conceptIds) if (!introducedAt.has(c)) errs.push(`concept "${c}" is never introduced`);
  for (const c of introducedAt.keys()) if (!reviewed.has(c)) warns.push(`concept "${c}" is never reviewed by a later problem`);
  const unused = [...all].filter((s) => !seen.has(s));
  if (unused.length) warns.push(`not in curriculum.json (not built): ${unused.join(', ')}`);
  return [errs, warns];
}

function checkCounts(total: number, visible: number): string[] {
  const e: string[] = [];
  // Early lessons can have very few distinct inputs (hello has one); everything else wants 8+.
  if (total < 1 || total > 20) e.push(`want 1-20 tests, have ${total}`);
  if (visible < 1 || visible > 5) e.push(`want 1-5 visible tests, have ${visible}`);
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
  const onPath = new Set(loadCurriculum().stages.flatMap((s) => s.path));
  let bad = 0;

  const [curErrs, curWarns] = checkCurriculum();
  for (const w of curWarns) console.log(yellow(`warn ${w}`));
  for (const e of curErrs) console.log(red(`FAIL ${e}`));
  if (curErrs.length) bad++;
  if (process.argv.includes('--meta')) {
    for (const slug of slugs) {
      const errs = checkMeta(loadProblem(slug), refSlugs, onPath.has(slug));
      if (errs.length) {
        bad++;
        console.log(`${red('FAIL')} ${slug}\n  - ${errs.join('\n  - ')}`);
      }
    }
    console.log(bad ? red(`\n${bad} problem(s) need work`) : green(`\nmetadata ok for ${slugs.length} problem(s)`));
    process.exit(bad ? 1 : 0);
  }
  const deps = await nodeRunner();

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
    errs.push(...checkMeta(p, refSlugs, onPath.has(slug)));
    const rp: RunnableProblem = { kind: p.meta.kind, harness: p.harness, header: p.header, tests: p.tests };

    const sol = await runTests(rp, p.solution, 'submit', deps);
    if (!sol.compile.ok) errs.push(`xcc: solution does not compile:\n${sol.compile.stderr}`);
    else {
      const visible = sol.results.filter((r) => !r.hidden).length;
      errs.push(...checkCounts(sol.total, visible));
      if (sol.total < 8 && p.meta.rating > 500) errs.push(`only ${sol.total} tests: problems past the first two want 8-20`);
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
        `${green('ok')}   ${slug.padEnd(28)} ${dim(`${p.meta.kind} ${p.meta.rating} ${sol.total} tests, wrong.c fails ${wrong.total - wrong.passed}`)}`,
      );
    }
  }

  console.log(bad ? red(`\n${bad} problem(s) need work`) : green(`\nall ${slugs.length} problem(s) valid`));
  process.exit(bad ? 1 : 0);
}

await main();
