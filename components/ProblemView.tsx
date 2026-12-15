'use client';
import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import type { ProblemContent } from '@/lib/content-types';
import Link from 'next/link';
import { attemptStats, formatDuration } from '@/lib/metrics';
import { warmRunner, runInBrowser } from '@/lib/runner/client';
import type { RunMode } from '@/lib/runner/protocol';
import type { CompileResult, TestResult, Verdict } from '@/lib/runner/types';
import { findEntry, nextAfter, path, stepLabel, todayDate } from '@/lib/curriculum';
import { getStore, type AttemptEvent } from '@/lib/store';
import { useAttempt, useProgress, useSettings } from '@/lib/store/hooks';
import { Editor, type VimMode } from './Editor';
import { Icon } from './Icon';
import { ManPage } from './ManPage';
import { TestReport } from './TestReport';

/** No input for this long and the timer stops counting. */
const IDLE_MS = 2 * 60_000;
const FLUSH_MS = 15_000;
const VERDICT_CHAR: Record<Verdict, string> = { pass: 'P', fail: 'F', crash: 'C', timeout: 'T' };

const countLoc = (src: string) => src.split('\n').filter((l) => l.trim() && !/^\s*(\/\/|\/\*|\*)/.test(l)).length;

export function ProblemView({ slug, devUnlocked }: { slug: string; devUnlocked?: boolean }) {
  const [problem, setProblem] = useState<ProblemContent | null>(null);
  const [loadError, setLoadError] = useState<string | null>(null);
  const attempt = useAttempt(slug);
  const [settings, saveSettings, settingsLoaded] = useSettings();
  const stats = useMemo(() => attemptStats(slug, attempt), [slug, attempt]);

  const [source, setSource] = useState<string | null>(null);
  const [docKey, setDocKey] = useState(0);
  const [mode, setMode] = useState<RunMode | null>(null);
  const [busy, setBusy] = useState(false);
  const [compile, setCompile] = useState<CompileResult | null>(null);
  const [results, setResults] = useState<TestResult[]>([]);
  const [total, setTotal] = useState<number | null>(null);
  const [solution, setSolution] = useState<string | null>(null);
  const [vimMode, setVimMode] = useState<VimMode>(null);
  const [, tick] = useState(0);
  const progress = useProgress();

  const entry = findEntry(slug)!;
  const label = entry.step !== null ? `${stepLabel(entry)}/${path.length}` : 'practice';

  useEffect(() => {
    let alive = true;
    fetch(`/content/p/${slug}.json`)
      .then((r) => (r.ok ? r.json() : Promise.reject(new Error(`HTTP ${r.status}`))))
      .then((p: ProblemContent) => alive && setProblem(p))
      .catch((e) => alive && setLoadError(String(e)));
    warmRunner();
    return () => {
      alive = false;
    };
  }, [slug]);

  // Initial source: the saved draft, else the starter. Also log the first open.
  const opened = useRef(false);
  useEffect(() => {
    if (!problem || attempt === undefined || source !== null) return;
    setSource(attempt?.draft ?? problem.starter);
    if (!opened.current && !attempt?.events.some((e) => e.t === 'open')) {
      opened.current = true;
      void getStore().appendEvents(slug, [{ t: 'open', at: Date.now() }]);
    }
  }, [problem, attempt, source, slug]);

  const log = useCallback((e: AttemptEvent | AttemptEvent[]) => getStore().appendEvents(slug, Array.isArray(e) ? e : [e]), [slug]);

  // ---- active-time tracking: counts while the tab is visible and you've typed recently ----
  const pending = useRef(0);
  const lastInput = useRef(Date.now());
  const solvedRef = useRef(false);
  solvedRef.current = stats.solved;

  const flush = useCallback(() => {
    const ms = pending.current;
    if (ms <= 0) return;
    pending.current = 0;
    void log({ t: 'active', at: Date.now(), ms });
  }, [log]);

  useEffect(() => {
    const onInput = () => (lastInput.current = Date.now());
    window.addEventListener('pointermove', onInput, { passive: true });
    window.addEventListener('keydown', onInput);
    const iv = setInterval(() => {
      const active =
        document.visibilityState === 'visible' && Date.now() - lastInput.current < IDLE_MS && !solvedRef.current;
      if (active) {
        pending.current += 1000;
        tick((n) => n + 1);
      }
    }, 1000);
    const fl = setInterval(flush, FLUSH_MS);
    const onVis = () => document.visibilityState === 'hidden' && flush();
    document.addEventListener('visibilitychange', onVis);
    window.addEventListener('pagehide', flush);
    return () => {
      clearInterval(iv);
      clearInterval(fl);
      document.removeEventListener('visibilitychange', onVis);
      window.removeEventListener('pagehide', flush);
      window.removeEventListener('pointermove', onInput);
      window.removeEventListener('keydown', onInput);
      flush();
    };
  }, [flush]);

  // ---- drafts ----
  const saveTimer = useRef<ReturnType<typeof setTimeout> | undefined>(undefined);
  const latest = useRef<string>('');
  const onChange = useCallback(
    (src: string) => {
      latest.current = src;
      setSource(src);
      clearTimeout(saveTimer.current);
      saveTimer.current = setTimeout(() => void getStore().saveDraft(slug, src), 400);
    },
    [slug],
  );
  useEffect(() => () => clearTimeout(saveTimer.current), []);

  const fetchSolution = useCallback(() => {
    fetch(`/content/solution/${slug}.c`)
      .then((r) => r.text())
      .then(setSolution)
      .catch(() => {});
  }, [slug]);

  useEffect(() => {
    if (solution === null && ((stats.solved && settings.showSolutionOnSolve) || (stats.gaveUp && !stats.solved))) fetchSolution();
  }, [stats.solved, stats.gaveUp, settings.showSolutionOnSolve, solution, fetchSolution]);

  // ---- run / submit ----
  const execute = useCallback(
    async (m: RunMode) => {
      if (!problem || busy || source === null) return;
      const src = latest.current || source;
      setBusy(true);
      setMode(m);
      setCompile(null);
      setResults([]);
      setTotal(null);
      flush();
      void getStore().saveDraft(slug, src);
      try {
        const run = await runInBrowser(
          { kind: problem.kind, harness: problem.harness, header: problem.header, tests: problem.tests },
          src,
          m,
          (r) => setResults((rs) => [...rs, r]),
        );
        setCompile(run.compile);
        setResults(run.results);
        setTotal(run.compile.ok ? run.total : null);
        const now = Date.now();
        const errors = run.compile.diagnostics.filter((d) => d.severity === 'error').length;
        const events: AttemptEvent[] = [
          {
            t: 'compile',
            at: now,
            ok: run.compile.ok,
            errors: run.compile.ok ? 0 : Math.max(1, errors),
            warnings: run.compile.diagnostics.length - errors,
          },
        ];
        if (run.compile.ok) {
          if (m === 'run') events.push({ t: 'run', at: now, passed: run.passed, total: run.total });
          else {
            const verdicts = [...run.results]
              .sort((a, b) => a.index - b.index)
              .map((r) => VERDICT_CHAR[r.verdict])
              .join('');
            events.push({ t: 'submit', at: now, passed: run.passed, total: run.total, verdicts });
            if (run.passed === run.total && run.total > 0 && !stats.solved)
              events.push({ t: 'solved', at: now + 1, date: todayDate(), loc: countLoc(src) });
          }
        }
        await log(events);
      } catch (e) {
        setCompile({ ok: false, diagnostics: [], stderr: `runner error: ${String(e)}`, ms: 0 });
      } finally {
        setBusy(false);
      }
    },
    [problem, busy, source, slug, flush, log, stats.solved],
  );

  const reset = () => {
    if (!problem || !confirm('Replace your code with the starter? (Your draft will be lost.)')) return;
    latest.current = problem.starter;
    setSource(problem.starter);
    setDocKey((k) => k + 1);
    void getStore().saveDraft(slug, problem.starter);
    void log({ t: 'reset', at: Date.now() });
  };

  const giveUp = () => {
    if (!confirm('Reveal the reference solution? You can still solve it afterwards, but it will be marked as revealed.')) return;
    void log({ t: 'gave_up', at: Date.now() });
    fetchSolution();
  };

  const openedTiers = useMemo(
    () => new Set((attempt?.events ?? []).flatMap((e) => (e.t === 'hint' ? [e.tier] : []))),
    [attempt],
  );

  if (loadError) return <div className="page fail">could not load problem {slug}: {loadError}</div>;
  if (!problem || source === null || !settingsLoaded) return <div className="page dim loading">loading {slug}</div>;

  const timer = stats.activeMs + (stats.solved ? 0 : pending.current);
  const ratingPoint = progress?.rating.points.find((p) => p.slug === slug);
  const next = progress ? nextAfter(slug, progress.solved) : null;
  const passedNow = results.filter((r) => r.verdict === 'pass').length;

  return (
    <>
      <div className="workspace">
        <section className="pane left" aria-label="problem">
          <ManPage
            problem={problem}
            label={label}
            solved={stats.solved}
            openedTiers={openedTiers}
            onOpenHint={(tier) => void log({ t: 'hint', at: Date.now(), tier })}
          />
        </section>
        <section className="pane right" aria-label="editor">
          <div className="toolbar">
            <button className="btn" onClick={() => execute('run')} disabled={busy} title="Ctrl-Enter">
              <Icon name="play" /> run <span className="k">^⏎</span>
            </button>
            <button className="btn primary" onClick={() => execute('submit')} disabled={busy} title="Ctrl-Shift-Enter">
              <Icon name="check" /> submit <span className="k">^⇧⏎</span>
            </button>
            <span className="spacer" />
            <button
              className="btn"
              onClick={() => saveSettings({ vim: !settings.vim })}
              aria-pressed={settings.vim}
              title="toggle vim keybindings"
            >
              :set {settings.vim ? 'vim' : 'novim'}
            </button>
            <button className="btn" onClick={reset} disabled={busy} title="reset to starter code">
              <Icon name="undo" /> reset
            </button>
            {!stats.solved && !stats.gaveUp && (
              <button className="btn" onClick={giveUp} title="reveal the reference solution">
                <Icon name="flag" /> give up
              </button>
            )}
          </div>

          <Editor
            initial={source}
            docKey={docKey}
            vimMode={settings.vim}
            diagnostics={compile?.diagnostics}
            onChange={onChange}
            onRun={() => execute('run')}
            onSubmit={() => execute('submit')}
            onSave={() => void getStore().saveDraft(slug, latest.current || source)}
            onActivity={() => (lastInput.current = Date.now())}
            onVimMode={setVimMode}
          />

          <div className="output">
          {stats.solved && (
            <div className="solved" role="status">
              <b className="pass">
                <Icon name="trophy" /> solved
              </b>{' '}
              in <b>{formatDuration(stats.activeMs)}</b> active, {stats.submits} submit{stats.submits === 1 ? '' : 's'},{' '}
              {stats.hintTiers.length} hint{stats.hintTiers.length === 1 ? '' : 's'}
              {stats.firstTry && <span className="accent">, first try</span>}
              {stats.revealedFirst && <span className="dim"> (after revealing)</span>}
              {ratingPoint && (
                <>
                  <br />
                  rating{' '}
                  <b className={ratingPoint.after >= ratingPoint.before ? 'pass' : 'fail'}>
                    {ratingPoint.after >= ratingPoint.before ? '+' : ''}
                    {ratingPoint.after - ratingPoint.before}
                  </b>{' '}
                  <span className="dim">
                    ({ratingPoint.before} -&gt; {ratingPoint.after}, score {ratingPoint.score.toFixed(2)} against{' '}
                    {problem.rating})
                  </span>
                </>
              )}
              {problem.takeaway && (
                <p className="takeaway">
                  <span className="dim">remember:</span> {problem.takeaway}
                </p>
              )}
              {next ? (
                <Link className="btn primary" href={`/p/${next.slug}`}>
                  <Icon name="arrow-right" /> next: {stepLabel(next)} {next.title}
                </Link>
              ) : (
                <Link className="btn primary" href="/progress">
                  <Icon name="chart" /> progress
                </Link>
              )}{' '}
              {solution === null && (
                <button className="btn" onClick={fetchSolution}>
                  <Icon name="eye" /> reference solution
                </button>
              )}
            </div>
          )}

          <TestReport mode={mode} busy={busy} compile={compile} results={results} total={total} kind={problem.kind} />

          {solution !== null && (
            <div className="solution-view">
              <div className="h2 bright">REFERENCE SOLUTION</div>
              <p className="dim">
                {stats.solved
                  ? "Compare approaches. Yours passing the same tests is what counts."
                  : 'Revealed. Read it, close it, and write your own from memory. Solving still records your time.'}
              </p>
              <pre>{solution}</pre>
            </div>
          )}
          </div>
        </section>
      </div>

      <footer className="statusbar" aria-label="status">
        <span>{label}</span>
        <span>{problem.title}</span>
        <span>
          {problem.kind} {problem.rating}
        </span>
        <span title="active time (pauses when idle or hidden)">
          <Icon name="clock" /> {formatDuration(timer)}
        </span>
        <span>
          {busy ? 'running…' : total !== null ? `tests ${passedNow}/${total}` : compile && !compile.ok ? 'compile error' : 'not run'}
        </span>
        {stats.solved && <span className="pass">solved</span>}
        {devUnlocked && <span className="warn">dev: unlocked</span>}
        <span className="grow" />
        {vimMode && <span className={`mode-${vimMode}`}>-- {vimMode.toUpperCase()} --</span>}
        <span className="dim">? keys</span>
      </footer>
    </>
  );
}
