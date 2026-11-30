'use client';
import type { RunMode } from '@/lib/runner/protocol';
import type { CompileResult, TestResult } from '@/lib/runner/types';

const TAG: Record<string, string> = { pass: 'PASS', fail: 'FAIL', crash: 'CRASH', timeout: 'TIME' };

interface Props {
  mode: RunMode | null;
  busy: boolean;
  compile: CompileResult | null;
  results: TestResult[];
  total: number | null;
  kind: 'fn' | 'prog';
}

export function TestReport({ mode, busy, compile, results, total, kind }: Props) {
  if (!mode) {
    return (
      <div className="report dim">
        <span className="line">$ make test</span>
        <span className="line">
          <kbd>Ctrl-Enter</kbd> runs the visible tests. <kbd>Ctrl-Shift-Enter</kbd> submits against all of them.
        </span>
      </div>
    );
  }
  const files = kind === 'fn' ? 'solution.c harness.c' : 'solution.c';
  const sorted = [...results].sort((a, b) => a.index - b.index);
  const passed = results.filter((r) => r.verdict === 'pass').length;
  return (
    <div className="report" aria-live="polite">
      <span className="line dim">$ make {mode === 'submit' ? 'submit' : 'test'}</span>
      <span className="line">
        <span className="dim">cc -std=c11 -Wall {files}</span>{' '}
        {!compile ? (
          <span className="loading dim">compiling</span>
        ) : compile.ok ? (
          <span className="pass">ok</span>
        ) : (
          <span className="fail">failed</span>
        )}
        {compile && <span className="dim"> ({Math.round(compile.ms)} ms)</span>}
      </span>
      {compile && compile.stderr.trim() && (
        <span className={`detail ${compile.ok ? 'warn' : 'fail'}`} style={{ paddingLeft: 0 }}>
          {compile.stderr.trim().replace(/\/work\//g, '')}
        </span>
      )}
      {sorted.map((r) => (
        <span key={r.index} className="line">
          <span className={`tag ${r.verdict}`}>[{TAG[r.verdict]}]</span>{' '}
          <span className="dim">{String(r.index).padStart(2, '0')}</span> {r.name}
          {r.hidden && <span className="dim"> (hidden)</span>}
          {r.message && <span className="detail">{r.message}</span>}
          {r.output && r.output.trim() && r.verdict !== 'pass' && (
            <span className="detail out">
              {kind === 'prog' ? 'stdout: ' : 'your output: '}
              {r.output.length > 600 ? r.output.slice(0, 600) + '…' : r.output}
            </span>
          )}
        </span>
      ))}
      {busy && compile?.ok && <span className="line loading dim">running</span>}
      {!busy && compile?.ok && total !== null && (
        <span className="line" style={{ marginTop: '0.5lh' }}>
          <b className={passed === total ? 'pass' : 'fail'}>
            {passed}/{total} passed
          </b>
          {mode === 'run' && <span className="dim"> (visible only. submit to run the hidden tests)</span>}
        </span>
      )}
    </div>
  );
}
