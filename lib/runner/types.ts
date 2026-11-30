export interface SourceFile {
  name: string;
  text: string;
}

export interface Diagnostic {
  file: string;
  line: number;
  col?: number;
  severity: 'error' | 'warning';
  message: string;
}

export interface CompileResult {
  ok: boolean;
  wasm?: Uint8Array;
  diagnostics: Diagnostic[];
  stderr: string;
  ms: number;
}

export interface ExecResult {
  code: number;
  stdout: string;
  stderr: string;
  /** Set when the program trapped (oob access, stack overflow, abort). */
  trap?: string;
  timedOut?: boolean;
  truncated: boolean;
  ms: number;
}

export type Verdict = 'pass' | 'fail' | 'crash' | 'timeout';

export interface TestResult {
  index: number;
  name: string;
  hidden: boolean;
  verdict: Verdict;
  /** Failure detail. Withheld (undefined) for hidden tests. */
  message?: string;
  /** Whatever the user's code printed, for visible tests. */
  output?: string;
  ms: number;
}

export interface TestRun {
  compile: CompileResult;
  results: TestResult[];
  passed: number;
  total: number;
}
