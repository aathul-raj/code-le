'use client';
import { useRef, useState } from 'react';
import { getStore } from '@/lib/store';
import { validateExport } from '@/lib/store/Store';
import { useSettings } from '@/lib/store/hooks';
import { catalog, path, practice } from '@/lib/curriculum';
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
        <b>code-le</b> - learn C by doing, from your first program to the hard problems
      </p>

      <h2>DESCRIPTION</h2>
      <p>
        A path of {path.length} problems in {catalog.stages.length} stages takes you from <code>printf</code> to
        allocators, encodings, parsers and a bytecode interpreter. You get no autocomplete and no assistant, just a
        lesson, a man page, an editor and a compiler.
      </p>
      <p>
        Your code is compiled and run <b>in your browser</b> by{' '}
        <a href="https://github.com/tyfkda/xcc">xcc</a>, a small C compiler that targets 32-bit WebAssembly. Nothing is
        uploaded. Once you&apos;ve loaded the site it works offline, compiler, lessons, hints and reference pages
        included. Only the optional further-reading links need the internet.
      </p>

      <h2>HOW IT TEACHES</h2>
      <p>The path is built on a few findings from learning research that hold up well:</p>
      <ul>
        <li>
          <b>Mastery before moving on.</b> Each problem unlocks only when the one before it is solved, so nothing builds
          on a gap. Revealing a solution doesn&apos;t unlock anything. You still have to write it yourself.
        </li>
        <li>
          <b>One new idea at a time.</b> Each problem introduces one concept, rarely two. Working memory is small, and a
          problem that teaches three things at once teaches none of them.
        </li>
        <li>
          <b>Explain, then do.</b> The LESSON section teaches the new concept from scratch, with a worked example of a
          related task. The problem then asks you to transfer it, not to copy it. Early problems give you more structure
          and later ones give you less, because guidance that helps a beginner gets in an expert&apos;s way.
        </li>
        <li>
          <b>A model of the machine.</b> C is easy once you can picture what it does to memory. Lessons draw the bytes,
          addresses and stack frames, and the concepts follow the order in which that picture gets built.
        </li>
        <li>
          <b>Retrieval and spacing.</b> Every problem reuses earlier concepts without telling you how. A concept counts
          as <i>mastered</i> only after you have used it again in a later problem. Practice problems give each stage
          more of these reps, mixed together.
        </li>
        <li>
          <b>Desirable difficulty.</b> Hidden tests go after the edge cases where real C code breaks: INT_MIN, the
          exact-fit buffer, the overlapping copy, the allocation that fails. Hints come in tiers and cost rating, so it
          pays to struggle a little first.
        </li>
      </ul>
      <p>
        Your rating works like chess Elo, with each first solve counting as a game against the problem. Concepts, rating
        and history are on <a href="/progress">progress</a>.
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
          {path.length} path and {practice.length} practice problems, {catalog.concepts.length} concepts. content{' '}
          {catalog.version}
        </span>
      </p>
    </div>
  );
}
