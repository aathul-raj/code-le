// Environment-agnostic compile + exec on top of xcc's self-hosted wasm compiler.
// Used by the browser worker and by scripts/validate.ts, so both paths behave identically.

import {
  WASI,
  File,
  OpenFile,
  ConsoleStdout,
  PreopenDirectory,
  Directory,
  type Inode,
} from '@bjorn3/browser_wasi_shim';
import type { CompileResult, Diagnostic, ExecResult, SourceFile } from './types';

/** path -> base64 contents, as produced by scripts/pack-sysroot.mjs */
export type Sysroot = Record<string, string>;

const OUTPUT_CAP = 256 * 1024;
/** xcc defaults to an 8 KiB shadow stack; give user code room for ordinary local arrays. */
const STACK_SIZE = 1024 * 1024;

function b64decode(s: string): Uint8Array {
  if (typeof atob === 'function') {
    const bin = atob(s);
    const out = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
    return out;
  }
  return new Uint8Array(Buffer.from(s, 'base64'));
}

/** Turns flat relative paths into the nested Map<string, Inode> the shim wants. */
function tree(entries: [string, Uint8Array][]): Map<string, Inode> {
  const root = new Map<string, Inode>();
  for (const [rel, data] of entries) {
    const parts = rel.split('/').filter(Boolean);
    let dir = root;
    for (const part of parts.slice(0, -1)) {
      let next = dir.get(part);
      if (!(next instanceof Directory)) {
        next = new Directory(new Map());
        dir.set(part, next);
      }
      dir = (next as Directory).contents;
    }
    dir.set(parts[parts.length - 1], new File(data));
  }
  return root;
}

function capture() {
  const chunks: Uint8Array[] = [];
  let size = 0;
  let truncated = false;
  const fd = new ConsoleStdout((buf) => {
    if (size >= OUTPUT_CAP) {
      truncated = true;
      return;
    }
    const room = OUTPUT_CAP - size;
    const piece = buf.length > room ? buf.slice(0, room) : buf.slice();
    if (buf.length > room) truncated = true;
    chunks.push(piece);
    size += piece.length;
  });
  const text = () => {
    const all = new Uint8Array(size);
    let off = 0;
    for (const c of chunks) {
      all.set(c, off);
      off += c.length;
    }
    return new TextDecoder().decode(all);
  };
  return { fd, text, truncated: () => truncated };
}

// xcc prints "path(line): [warning: ]message", then the source line, then a caret line.
const DIAG_RE = /^(\/work\/)?([^\s()]+)\((\d+)\):\s*(warning:\s*)?(.*)$/;

export function parseDiagnostics(stderr: string): Diagnostic[] {
  const lines = stderr.split('\n');
  const out: Diagnostic[] = [];
  for (let i = 0; i < lines.length; i++) {
    const m = DIAG_RE.exec(lines[i]);
    if (!m) continue;
    const d: Diagnostic = {
      file: m[2],
      line: Number(m[3]),
      severity: m[4] ? 'warning' : 'error',
      message: m[5].trim(),
    };
    const caret = lines[i + 2];
    if (caret !== undefined && /^\s*\^~*\s*$/.test(caret)) {
      d.col = caret.indexOf('^') + 1;
      i += 2;
    }
    out.push(d);
  }
  return out;
}

export class Toolchain {
  private sysInclude: [string, Uint8Array][] = [];
  private sysLib: [string, Uint8Array][] = [];
  private cc: WebAssembly.Module;

  // Plain fields only: this file must also load under node's strip-only TS mode (validate workers).
  constructor(cc: WebAssembly.Module, sysroot: Sysroot) {
    this.cc = cc;
    for (const [path, b64] of Object.entries(sysroot)) {
      const data = b64decode(b64);
      if (path.startsWith('/usr/include/')) this.sysInclude.push([path.slice('/usr/include/'.length), data]);
      else if (path.startsWith('/usr/lib/')) this.sysLib.push([path.slice('/usr/lib/'.length), data]);
    }
  }

  async compile(files: SourceFile[], extraFlags: string[] = []): Promise<CompileResult> {
    const t0 = now();
    const enc = new TextEncoder();
    const work = new PreopenDirectory('/work', tree(files.map((f) => [f.name, enc.encode(f.text)])));
    const err = capture();
    const out = capture();
    const cfiles = files.filter((f) => f.name.endsWith('.c')).map((f) => `/work/${f.name}`);
    const args = ['cc', '-std=c11', '-Wall', '-I/work', `--stack-size=${STACK_SIZE}`, ...extraFlags, '-o', '/work/a.wasm', ...cfiles];
    const wasi = new WASI(args, [], [
      new OpenFile(new File([])),
      out.fd,
      err.fd,
      new PreopenDirectory('/usr/include', tree(this.sysInclude)),
      new PreopenDirectory('/usr/lib', tree(this.sysLib)),
      work,
      new PreopenDirectory("/tmp", new Map()),
    ], { debug: false });
    const inst = await WebAssembly.instantiate(this.cc, { wasi_snapshot_preview1: wasi.wasiImport });
    let code: number;
    try {
      code = wasi.start(inst as never);
    } catch (e) {
      const stderr = err.text() + `\ninternal compiler error: ${String(e)}`;
      return { ok: false, diagnostics: parseDiagnostics(stderr), stderr, ms: now() - t0 };
    }
    const stderr = err.text() + out.text();
    const bin = work.dir.contents.get('a.wasm');
    const ok = code === 0 && bin instanceof File;
    return {
      ok,
      wasm: ok ? (bin as File).data.slice() : undefined,
      diagnostics: parseDiagnostics(stderr),
      stderr,
      ms: now() - t0,
    };
  }
}

/** Runs a compiled program to completion. Infinite loops are the caller's problem (kill the worker). */
export async function execWasm(
  module: WebAssembly.Module,
  args: string[],
  stdin: string,
): Promise<ExecResult> {
  const t0 = now();
  const out = capture();
  const err = capture();
  const wasi = new WASI(['prog', ...args], [], [
    new OpenFile(new File(new TextEncoder().encode(stdin))),
    out.fd,
    err.fd,
  ], { debug: false });
  let code = 0;
  let trap: string | undefined;
  try {
    const inst = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: wasi.wasiImport });
    code = wasi.start(inst as never);
  } catch (e) {
    trap = describeTrap(e);
    code = 134;
  }
  return {
    code,
    stdout: out.text(),
    stderr: err.text(),
    trap,
    truncated: out.truncated() || err.truncated(),
    ms: now() - t0,
  };
}

function describeTrap(e: unknown): string {
  const msg = e instanceof Error ? e.message : String(e);
  if (/out of bounds/i.test(msg)) return `segfault-ish: ${msg}`;
  if (/call stack|stack overflow/i.test(msg)) return 'stack overflow (runaway recursion?)';
  if (/unreachable/i.test(msg)) return 'abort / unreachable executed (assert failed or abort() called?)';
  if (/divide by zero|integer overflow/i.test(msg)) return `arithmetic trap: ${msg}`;
  return msg;
}

function now() {
  return typeof performance !== 'undefined' ? performance.now() : Date.now();
}
