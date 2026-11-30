'use client';
import Link from 'next/link';
import { useMemo } from 'react';
import { activityGrid, formatDuration, globalStats, type GroupStat } from '@/lib/metrics';
import { catalog, dayLabel, findEntry, releaseDay, todayDate, todayNumber } from '@/lib/schedule';
import { useAttempts } from '@/lib/store/hooks';

const pct = (x?: number) => (x === undefined ? '--' : `${Math.round(x * 100)}%`);

function Bar({ value, max, width = 20 }: { value: number; max: number; width?: number }) {
  const n = max ? Math.round((value / max) * width) : 0;
  return (
    <span className="bar">
      {'#'.repeat(n)}
      <span className="empty">{'.'.repeat(width - n)}</span>
    </span>
  );
}

function Groups({ groups }: { groups: GroupStat[] }) {
  if (!groups.length) return <p className="dim">nothing attempted yet.</p>;
  const max = Math.max(...groups.map((g) => g.attempted));
  return (
    <table className="ls body" style={{ width: 'auto' }}>
      <tbody>
        {groups.map((g) => (
          <tr key={g.key}>
            <td>{g.key}</td>
            <td>
              <Bar value={g.solved} max={max} />
            </td>
            <td>
              {g.solved}/{g.attempted}
            </td>
            <td className="dim">median {formatDuration(g.medianMs)}</td>
          </tr>
        ))}
      </tbody>
    </table>
  );
}

const DOW = ['S', 'M', 'T', 'W', 'T', 'F', 'S'];

export function Stats() {
  const attempts = useAttempts();
  const today = todayNumber();
  const s = useMemo(() => (attempts ? globalStats(catalog.problems, attempts, today) : null), [attempts, today]);
  if (!s) return <div className="page dim loading">loading</div>;

  const grid = activityGrid(s.activity, todayDate(), 26);
  const releasedCount = Math.min(today + 1, catalog.problems.length);
  const history = [...s.perProblem.values()]
    .filter((p) => p.solved)
    .sort((a, b) => (b.solvedAt ?? 0) - (a.solvedAt ?? 0));

  return (
    <div className="page man">
      <h2>STATS</h2>
      <p className="dim">Derived from your local history. Nothing leaves this browser.</p>
      <dl className="kv">
        <dt>solved</dt>
        <dd>
          {s.solved} <span className="dim">of {releasedCount} released</span>
          {s.revealed > 0 && <span className="dim">, {s.revealed} revealed</span>}
        </dd>
        <dt>backlog</dt>
        <dd>{s.backlog}</dd>
        <dt>streak</dt>
        <dd>
          <span className={s.streak ? 'accent' : ''}>{s.streak}</span> day{s.streak === 1 ? '' : 's'}{' '}
          <span className="dim">(longest {s.longestStreak}; a day counts when you solve that day&apos;s problem on the day)</span>
        </dd>
        <dt>median time</dt>
        <dd>{formatDuration(s.medianMs)}</dd>
        <dt>fastest</dt>
        <dd>
          {s.fastest ? (
            <>
              {formatDuration(s.fastest.ms)} <span className="dim">{findEntry(s.fastest.slug)?.title ?? s.fastest.slug}</span>
            </>
          ) : (
            '--'
          )}
        </dd>
        <dt>time at the keys</dt>
        <dd>{formatDuration(s.totalActiveMs)}</dd>
        <dt>first-try solves</dt>
        <dd>{pct(s.firstTryRate)}</dd>
        <dt>clean first compile</dt>
        <dd>{pct(s.firstCompileRate)}</dd>
        <dt>no-hint solves</dt>
        <dd>{pct(s.noHintRate)}</dd>
        <dt>avg submits to solve</dt>
        <dd>{s.avgSubmits?.toFixed(1) ?? '--'}</dd>
      </dl>

      <h2>ACTIVITY</h2>
      <div className="body" style={{ display: 'flex', gap: '1ch' }} aria-label="solves per day, last 26 weeks">
        <div className="grid-act dim">
          {DOW.map((d, i) => (
            <span key={i}>{i % 2 ? d : ''}</span>
          ))}
        </div>
        <div className="grid-act">
          {grid[0].map((_, col) =>
            grid.map((row, r) => {
              const cell = row[col];
              if (!cell) return <span key={`${col}-${r}`} />;
              const [date, n] = cell;
              const cls = n < 0 ? 'lvlf' : n === 0 ? 'lvl0' : n === 1 ? 'lvl1' : 'lvl2';
              return (
                <span key={date} className={cls} title={n >= 0 ? `${date}: ${n} solved` : undefined}>
                  {n <= 0 ? '·' : n === 1 ? '+' : '#'}
                </span>
              );
            }),
          )}
        </div>
      </div>
      <p className="dim">· none, + one, # two or more</p>

      <h2>BY TOPIC</h2>
      <Groups groups={s.byTopic} />
      <h2>BY DIFFICULTY</h2>
      <Groups groups={[...s.byDifficulty].sort((a, b) => a.key.localeCompare(b.key))} />

      <h2>HISTORY</h2>
      <div className="body">
        {history.length === 0 ? (
          <span className="dim">no solves yet. today&apos;s problem is waiting.</span>
        ) : (
          <table className="ls">
            <thead>
              <tr>
                <th>day</th>
                <th>solved</th>
                <th>time</th>
                <th>submits</th>
                <th>hints</th>
                <th>loc</th>
                <th>name</th>
              </tr>
            </thead>
            <tbody>
              {history.map((h) => {
                const e = findEntry(h.slug);
                const d = releaseDay(h.slug);
                return (
                  <tr key={h.slug}>
                    <td className="dim">{d >= 0 ? dayLabel(d) : '----'}</td>
                    <td className="dim">{h.solvedDate}</td>
                    <td>{formatDuration(h.activeMs)}</td>
                    <td>
                      {h.submits}
                      {h.firstTry && <span className="accent"> *</span>}
                    </td>
                    <td>{h.hintTiers.length ? h.hintTiers.join(',') : <span className="dim">-</span>}</td>
                    <td className="dim">{h.loc ?? ''}</td>
                    <td>
                      <Link href={`/p/${h.slug}`}>{e?.title ?? h.slug}</Link>
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        )}
      </div>
      <p className="dim">* first try</p>
    </div>
  );
}
