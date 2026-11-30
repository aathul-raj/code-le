/// <reference lib="webworker" />
// One worker type, two instances: one compiles (keeps the toolchain warm), one executes
// (killed and respawned by the main thread when a test times out).
import { Toolchain, execWasm, type Sysroot } from './core';
import type { SourceFile } from './types';

type Req =
  | { id: number; type: 'compile'; files: SourceFile[] }
  | { id: number; type: 'exec'; wasm: Uint8Array; args: string[]; stdin: string };

let toolchain: Promise<Toolchain> | null = null;
function getToolchain() {
  toolchain ??= (async () => {
    const [cc, sysroot] = await Promise.all([
      WebAssembly.compileStreaming(fetch('/xcc/cc.wasm')),
      fetch('/xcc/sysroot.json').then((r) => r.json() as Promise<Sysroot>),
    ]);
    return new Toolchain(cc, sysroot);
  })();
  return toolchain;
}

// Cache the last compiled user module: a submit runs it once per test.
let lastWasm: Uint8Array | null = null;
let lastModule: WebAssembly.Module | null = null;

self.onmessage = async (ev: MessageEvent<Req>) => {
  const req = ev.data;
  try {
    if (req.type === 'compile') {
      const r = await (await getToolchain()).compile(req.files);
      self.postMessage({ id: req.id, ok: true, value: r });
    } else {
      if (lastWasm !== req.wasm) {
        lastModule = await WebAssembly.compile(req.wasm as BufferSource);
        lastWasm = req.wasm;
      }
      const r = await execWasm(lastModule!, req.args, req.stdin);
      self.postMessage({ id: req.id, ok: true, value: r });
    }
  } catch (e) {
    self.postMessage({ id: req.id, ok: false, error: String(e) });
  }
};
