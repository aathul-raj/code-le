import { parentPort, workerData } from 'node:worker_threads';
// Runs under node's native type stripping (no tsx in workers), hence the explicit extension.
import { execWasm } from '../../lib/runner/core.ts';

const { wasm, args, stdin } = workerData as { wasm: Uint8Array; args: string[]; stdin: string };
const mod = await WebAssembly.compile(wasm as BufferSource);
parentPort!.postMessage(await execWasm(mod, args, stdin));
