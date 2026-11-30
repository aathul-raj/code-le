// Node implementation of RunnerDeps: same xcc toolchain and shim as the browser.
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { Worker } from 'node:worker_threads';
import { Toolchain, type Sysroot } from '../../lib/runner/core';
import type { RunnerDeps } from '../../lib/runner/protocol';
import type { ExecResult } from '../../lib/runner/types';

const ROOT = join(import.meta.dirname, '..', '..');

export async function nodeRunner(): Promise<RunnerDeps> {
  const cc = await WebAssembly.compile(readFileSync(join(ROOT, 'public/xcc/cc.wasm')));
  const sysroot = JSON.parse(readFileSync(join(ROOT, 'public/xcc/sysroot.json'), 'utf8')) as Sysroot;
  const tc = new Toolchain(cc, sysroot);
  return {
    testHeader: readFileSync(join(ROOT, 'content/harness/test.h'), 'utf8'),
    compile: (files) => tc.compile(files),
    exec: (wasm, args, stdin, timeoutMs) =>
      new Promise<ExecResult>((resolve, reject) => {
        const w = new Worker(join(import.meta.dirname, 'exec-worker.ts'), {
          workerData: { wasm, args, stdin },
        });
        const t0 = Date.now();
        const timer = setTimeout(() => {
          void w.terminate();
          resolve({ code: 124, stdout: '', stderr: '', timedOut: true, truncated: false, ms: Date.now() - t0 });
        }, timeoutMs);
        w.once('message', (r: ExecResult) => {
          clearTimeout(timer);
          void w.terminate();
          resolve(r);
        });
        w.once('error', (e) => {
          clearTimeout(timer);
          reject(e);
        });
      }),
  };
}
