// Test orchestration shared by the browser and scripts/validate.ts.
// The caller injects compile/exec so this file stays free of workers, fs, and timers.

import type { CompileResult, ExecResult, SourceFile, TestResult, TestRun } from './types';

export interface ProgTest {
  name: string;
  stdin: string;
  stdout: string;
  hidden: boolean;
  args?: string[];
}

export interface RunnableProblem {
  kind: 'fn' | 'prog';
  /** fn: the harness file that calls the user's code. */
  harness?: string;
  /** Optional shared header (types, prototypes) visible to both sides. */
  header?: string;
  /** prog: stdin/stdout cases. */
  tests?: ProgTest[];
}

export interface RunnerDeps {
  compile(files: SourceFile[]): Promise<CompileResult>;
  exec(wasm: Uint8Array, args: string[], stdin: string, timeoutMs: number): Promise<ExecResult>;
  testHeader: string;
}

export type RunMode = 'run' | 'submit';

export const TIMEOUT_MS = 2000;

export function sourcesFor(problem: RunnableProblem, user: string, testHeader: string): SourceFile[] {
  const files: SourceFile[] = [{ name: 'solution.c', text: user }];
  if (problem.header) files.push({ name: 'problem.h', text: problem.header });
  if (problem.kind === 'fn') {
    files.push({ name: 'harness.c', text: problem.harness ?? '' });
    files.push({ name: 'test.h', text: testHeader });
  }
  return files;
}

interface Listed {
  index: number;
  hidden: boolean;
  name: string;
}

export function parseList(stdout: string): Listed[] | null {
  const out: Listed[] = [];
  let count = -1;
  for (const line of stdout.split('\n')) {
    const n = /^@@N (\d+)$/.exec(line);
    if (n) count = Number(n[1]);
    const l = /^@@L (\d+) ([vh]) (.*)$/.exec(line);
    if (l) out.push({ index: Number(l[1]), hidden: l[2] === 'h', name: l[3] });
  }
  return count === out.length ? out : null;
}

/** Splits a single-test run into the user's own output and the harness verdict. */
export function parseVerdict(stdout: string): { output: string; pass: boolean | null; message?: string } {
  const p = stdout.lastIndexOf('\n@@P');
  const f = stdout.indexOf('\n@@F ');
  if (f !== -1) {
    const end = stdout.indexOf('\n', f + 1);
    return {
      output: stdout.slice(0, f),
      pass: false,
      message: stdout.slice(f + 5, end === -1 ? undefined : end),
    };
  }
  if (p !== -1) return { output: stdout.slice(0, p), pass: true };
  return { output: stdout, pass: null };
}

export function normalizeOutput(s: string): string {
  return s
    .replace(/\r\n/g, '\n')
    .split('\n')
    .map((l) => l.replace(/[ \t]+$/, ''))
    .join('\n')
    .replace(/\n+$/, '');
}

function quote(s: string, max = 80): string {
  const j = JSON.stringify(s);
  return j.length > max ? j.slice(0, max) + '…' : j;
}

export function diffOutput(got: string, want: string): string | null {
  const g = normalizeOutput(got).split('\n');
  const w = normalizeOutput(want).split('\n');
  const n = Math.max(g.length, w.length);
  for (let i = 0; i < n; i++) {
    if (g[i] !== w[i]) {
      if (g[i] === undefined) return `line ${i + 1}: output ended early, want ${quote(w[i])}`;
      if (w[i] === undefined) return `line ${i + 1}: unexpected extra output ${quote(g[i])}`;
      return `line ${i + 1}: got ${quote(g[i])}, want ${quote(w[i])}`;
    }
  }
  return null;
}

function crashMessage(r: ExecResult): string {
  if (r.timedOut) return `timed out after ${TIMEOUT_MS}ms (infinite loop?)`;
  if (r.trap) return r.trap;
  return `exited with status ${r.code}${r.stderr ? `: ${r.stderr.trim().slice(0, 200)}` : ''}`;
}

export async function runTests(
  problem: RunnableProblem,
  user: string,
  mode: RunMode,
  deps: RunnerDeps,
  onResult?: (r: TestResult) => void,
): Promise<TestRun> {
  const compile = await deps.compile(sourcesFor(problem, user, deps.testHeader));
  const run: TestRun = { compile, results: [], passed: 0, total: 0 };
  if (!compile.ok || !compile.wasm) return run;
  const wasm = compile.wasm;

  const push = (r: TestResult) => {
    if (r.hidden) {
      delete r.message;
      delete r.output;
    }
    run.results.push(r);
    if (r.verdict === 'pass') run.passed++;
    onResult?.(r);
  };

  if (problem.kind === 'prog') {
    const tests = (problem.tests ?? []).map((t, index) => ({ ...t, index }));
    const chosen = mode === 'submit' ? tests : tests.filter((t) => !t.hidden);
    run.total = chosen.length;
    for (const t of chosen) {
      const r = await deps.exec(wasm, t.args ?? [], t.stdin, TIMEOUT_MS);
      const base = { index: t.index, name: t.name, hidden: t.hidden, ms: r.ms, output: r.stdout };
      if (r.timedOut) push({ ...base, verdict: 'timeout', message: crashMessage(r) });
      else if (r.trap || r.code !== 0) push({ ...base, verdict: 'crash', message: crashMessage(r) });
      else {
        const d = diffOutput(r.stdout, t.stdout);
        push({ ...base, verdict: d ? 'fail' : 'pass', message: d ?? undefined });
      }
    }
    return run;
  }

  const listing = await deps.exec(wasm, ['list'], '', TIMEOUT_MS);
  const tests = parseList(listing.stdout);
  if (!tests) {
    run.compile = {
      ...compile,
      ok: false,
      stderr: `${compile.stderr}\nharness: could not list tests (${crashMessage(listing)}). Did you define main()?`,
    };
    return run;
  }
  const chosen = mode === 'submit' ? tests : tests.filter((t) => !t.hidden);
  run.total = chosen.length;
  for (const t of chosen) {
    const r = await deps.exec(wasm, [String(t.index)], '', TIMEOUT_MS);
    const v = parseVerdict(r.stdout);
    const base = { index: t.index, name: t.name, hidden: t.hidden, ms: r.ms, output: v.output };
    if (r.timedOut) push({ ...base, verdict: 'timeout', message: crashMessage(r) });
    else if (v.pass === true) push({ ...base, verdict: 'pass' });
    else if (v.pass === false) push({ ...base, verdict: 'fail', message: v.message });
    else push({ ...base, verdict: 'crash', message: crashMessage(r) });
  }
  return run;
}
