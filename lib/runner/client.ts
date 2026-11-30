'use client';
// Main-thread side of the runner: owns the workers and enforces timeouts.
import { runTests, type RunMode, type RunnableProblem, type RunnerDeps } from './protocol';
import type { CompileResult, ExecResult, SourceFile, TestResult, TestRun } from './types';

type Pending = { resolve: (v: unknown) => void; reject: (e: unknown) => void };

class WorkerHandle {
  private w: Worker | null = null;
  private seq = 0;
  private pending = new Map<number, Pending>();

  private get worker(): Worker {
    if (!this.w) {
      this.w = new Worker(new URL('./runner.worker.ts', import.meta.url), { type: 'module' });
      this.w.onmessage = (ev) => {
        const { id, ok, value, error } = ev.data;
        const p = this.pending.get(id);
        if (!p) return;
        this.pending.delete(id);
        if (ok) p.resolve(value);
        else p.reject(new Error(error));
      };
    }
    return this.w;
  }

  call<T>(msg: Record<string, unknown>, timeoutMs?: number, onTimeout?: () => T): Promise<T> {
    const id = ++this.seq;
    return new Promise<T>((resolve, reject) => {
      let timer: ReturnType<typeof setTimeout> | undefined;
      this.pending.set(id, {
        resolve: (v) => {
          clearTimeout(timer);
          resolve(v as T);
        },
        reject: (e) => {
          clearTimeout(timer);
          reject(e);
        },
      });
      if (timeoutMs !== undefined && onTimeout) {
        timer = setTimeout(() => {
          this.pending.delete(id);
          this.kill();
          resolve(onTimeout());
        }, timeoutMs);
      }
      this.worker.postMessage({ id, ...msg });
    });
  }

  /** Terminate (the only way to stop a runaway wasm loop) and reject anything in flight. */
  kill() {
    this.w?.terminate();
    this.w = null;
    for (const p of this.pending.values()) p.reject(new Error('worker terminated'));
    this.pending.clear();
  }

  warm() {
    void this.worker;
  }
}

let compiler: WorkerHandle | null = null;
let executor: WorkerHandle | null = null;
let testHeader: Promise<string> | null = null;

function deps(): RunnerDeps & { header: Promise<string> } {
  compiler ??= new WorkerHandle();
  executor ??= new WorkerHandle();
  testHeader ??= fetch('/content/test.h').then((r) => r.text());
  const c = compiler;
  const x = executor;
  return {
    header: testHeader,
    testHeader: '',
    compile: (files: SourceFile[]) => c.call<CompileResult>({ type: 'compile', files }),
    exec: (wasm, args, stdin, timeoutMs) => {
      const t0 = performance.now();
      return x.call<ExecResult>({ type: 'exec', wasm, args, stdin }, timeoutMs + 250, () => ({
        code: 124,
        stdout: '',
        stderr: '',
        timedOut: true,
        truncated: false,
        ms: performance.now() - t0,
      }));
    },
  };
}

/** Start loading the compiler before the user's first run. */
export function warmRunner() {
  const d = deps();
  void d.compile([{ name: 'solution.c', text: 'int main(void){return 0;}' }]).catch(() => {});
}

export async function runInBrowser(
  problem: RunnableProblem,
  source: string,
  mode: RunMode,
  onResult?: (r: TestResult) => void,
): Promise<TestRun> {
  const d = deps();
  const header = await d.header;
  return runTests(problem, source, mode, { ...d, testHeader: header }, onResult);
}
