'use client';
import Link from 'next/link';
import { useMemo, useState } from 'react';
import { formatDuration, globalStats, type AttemptStats } from '@/lib/metrics';
import { catalog, dayLabel, released, todayNumber, type DayInfo } from '@/lib/schedule';
import { useAttempts } from '@/lib/store/hooks';

type Status = 'new' | 'wip' | 'rev' | 'ok';
const STATUS_CLASS: Record<Status, string> = { new: 'accent', wip: 'warn', rev: 'fail', ok: 'pass' };

function statusOf(s: AttemptStats | undefined): Status {
  if (s?.solved) return 'ok';
  if (s?.gaveUp) return 'rev';
  if (s?.opened) return 'wip';
  return 'new';
}

export function Backlog() {
  const attempts = useAttempts();
  const today = todayNumber();
  const [topic, setTopic] = useState('');
  const [sort, setSort] = useState<'date' | 'difficulty'>('date');
  const stats = useMemo(
    () => (attempts ? globalStats(catalog.problems, attempts, today) : null),
    [attempts, today],
  );
  if (!stats) return <div className="page dim loading">loading</div>;

  const topics = [...new Set(catalog.problems.flatMap((p) => p.topics))].sort();
  const rows = released(today).filter((d) => !topic || d.problem.topics.includes(topic));
  if (sort === 'difficulty') rows.sort((a, b) => a.problem.difficulty - b.problem.difficulty || b.day - a.day);
  const todo = rows.filter((d) => !stats.perProblem.get(d.problem.slug)?.solved);
  const done = rows.filter((d) => stats.perProblem.get(d.problem.slug)?.solved);

  const table = (list: DayInfo[]) => (
    <table className="ls">
      <thead>
        <tr>
          <th>day</th>
          <th>date</th>
          <th>st</th>
          <th>d</th>
          <th>kind</th>
          <th>time</th>
          <th>name</th>
          <th>topics</th>
        </tr>
      </thead>
      <tbody>
        {list.map((d) => {
          const s = stats.perProblem.get(d.problem.slug);
          const st = statusOf(s);
          return (
            <tr key={d.problem.slug}>
              <td className="dim">{dayLabel(d.day)}</td>
              <td className="dim">{d.date}</td>
              <td className={STATUS_CLASS[st]}>{st}</td>
              <td>{d.problem.difficulty}</td>
              <td className="dim">{d.problem.kind}</td>
              <td>{s?.solved ? formatDuration(s.activeMs) : s?.opened ? <span className="dim">{formatDuration(s.activeMs)}</span> : ''}</td>
              <td>
                <Link href={d.day === today ? '/' : `/p/${d.problem.slug}`}>{d.problem.title}</Link>
                {d.day === today && <span className="accent"> &lt;- today</span>}
              </td>
              <td className="dim wrap">{d.problem.topics.join(',')}</td>
            </tr>
          );
        })}
      </tbody>
    </table>
  );

  return (
    <div className="page man">
      <h2>BACKLOG</h2>
      <p>
        Every released problem you haven&apos;t solved yet. Do them in any order, any time. Missed days stay here until
        you solve them.
      </p>
      <p className="dim">
        <label>
          topic{' '}
          <select value={topic} onChange={(e) => setTopic(e.target.value)}>
            <option value="">all</option>
            {topics.map((t) => (
              <option key={t}>{t}</option>
            ))}
          </select>
        </label>{' '}
        <label>
          sort{' '}
          <select value={sort} onChange={(e) => setSort(e.target.value as 'date' | 'difficulty')}>
            <option value="date">newest</option>
            <option value="difficulty">easiest</option>
          </select>
        </label>{' '}
        <span>
          st: <span className="accent">new</span> untouched, <span className="warn">wip</span> started,{' '}
          <span className="fail">rev</span> solution revealed, <span className="pass">ok</span> solved
        </span>
      </p>
      <div className="h2">
        TODO <span className="dim">({todo.length})</span>
      </div>
      <div className="body">{todo.length ? table(todo) : <span className="pass">all caught up.</span>}</div>
      <div className="h2">
        DONE <span className="dim">({done.length})</span>
      </div>
      <div className="body">{done.length ? table(done) : <span className="dim">nothing solved yet.</span>}</div>
    </div>
  );
}
