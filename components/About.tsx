'use client';
import { useRef, useState } from 'react';
import { getStore } from '@/lib/store';
import { validateExport } from '@/lib/store/Store';
import { useSettings } from '@/lib/store/hooks';
import { catalog } from '@/lib/schedule';
import { Icon } from './Icon';
import { Keys } from './Keys';

export function About() {
  const [settings, save, loaded] = useSettings();
  const [msg, setMsg] = useState<string | null>(null);
  const file = useRef<HTMLInputElement>(null);

  const doExport = async () => {
    const blob = await getStore().exportAll();
    const url = URL.createObjectURL(new Blob([JSON.stringify(blob, null, 2)], { type: 'application/json' }));
    const a = document.createElement('a');
    a.href = url;
    a.download = `code-le-${new Date().toISOString().slice(0, 10)}.json`;
    a.click();
    URL.revokeObjectURL(url);
    setMsg(`exported ${blob.attempts.length} attempts`);
  };

  const doImport = async (f: File) => {
    try {
      const blob = validateExport(JSON.parse(await f.text()));
      await getStore().importAll(blob);
      setMsg(`imported ${blob.attempts.length} attempts (merged with existing history)`);
    } catch (e) {
      setMsg(`import failed: ${e instanceof Error ? e.message : String(e)}`);
    }
  };

  return (
    <div className="page man">
      <h2>NAME</h2>
      <p>
        <b>code-le</b> - a daily C problem, solved by you
      </p>

      <h2>DESCRIPTION</h2>
      <p>
        Every day there is one new problem in C, sized for 10 to 30 minutes. You get no autocomplete and no assistant,
        just a man page, an editor, and a compiler. The point is to keep the skill in your own hands.
      </p>
      <p>
        Your code is compiled and run <b>in your browser</b> by{' '}
        <a href="https://github.com/tyfkda/xcc">xcc</a>, a small C compiler that targets 32-bit WebAssembly. Nothing is
        uploaded. Once you&apos;ve loaded the site, it works offline, including the compiler, every hint and every
        reference page.
      </p>
      <p>
        Missed a day? It goes to your <a href="/backlog">backlog</a> and stays there until you solve it. Each problem
        has three hints that unlock in order. Hints are recorded in your stats, and nobody else ever sees them.
      </p>

      <h2>DIALECT</h2>
      <p>
        C11 on a 32-bit target: <code>int</code>, <code>long</code> and pointers are 4 bytes, and{' '}
        <code>long long</code> is 8. Use <code>&lt;stdint.h&gt;</code> when width matters. The standard library is
        xcc&apos;s libc, so stdio, stdlib, string, ctype and math are there. POSIX extras are not. There is no
        sanitizer, so the hidden tests do the checking.
      </p>

      <h2>KEYS</h2>
      <Keys />

      <h2>SETTINGS</h2>
      {loaded && (
        <dl className="kv">
          <dt>vim keybindings</dt>
          <dd>
            <button className="btn" onClick={() => save({ vim: !settings.vim })} aria-pressed={settings.vim}>
              {settings.vim ? 'on' : 'off'}
            </button>
          </dd>
          <dt>theme</dt>
          <dd>
            {(['system', 'dark', 'light'] as const).map((t) => (
              <button
                key={t}
                className={`btn${settings.theme === t ? ' primary' : ''}`}
                onClick={() => save({ theme: t })}
                aria-pressed={settings.theme === t}
                style={{ marginRight: '1ch' }}
              >
                {t}
              </button>
            ))}
          </dd>
          <dt>show reference solution after solving</dt>
          <dd>
            <button
              className="btn"
              onClick={() => save({ showSolutionOnSolve: !settings.showSolutionOnSolve })}
              aria-pressed={settings.showSolutionOnSolve}
            >
              {settings.showSolutionOnSolve ? 'on' : 'off'}
            </button>
          </dd>
        </dl>
      )}

      <h2>FILES</h2>
      <p>
        Your history lives in this browser&apos;s IndexedDB, nowhere else. Clearing site data erases it, so export a
        backup now and then. Importing merges with what&apos;s already here.
      </p>
      <p>
        <button className="btn" onClick={doExport}>
          <Icon name="download" /> export history
        </button>{' '}
        <button className="btn" onClick={() => file.current?.click()}>
          <Icon name="upload" /> import history
        </button>
        <input
          ref={file}
          type="file"
          accept="application/json,.json"
          className="sr-only"
          onChange={(e) => e.target.files?.[0] && doImport(e.target.files[0])}
        />
        {msg && <span className="dim"> {msg}</span>}
      </p>

      <h2>AUTHORS</h2>
      <p>
        Compiler: xcc by tyfkda (MIT). Icons: pixelarticons (MIT). Typeface: Iosevka (OFL).{' '}
        <span className="dim">
          {catalog.problems.length} problems scheduled since {catalog.epoch}. content {catalog.version}
        </span>
      </p>
    </div>
  );
}
