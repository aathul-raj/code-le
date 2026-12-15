'use client';
import Link from 'next/link';
import { catalog, findEntry, path, practice, stepLabel, todayDate } from '@/lib/curriculum';
import { ELO_K, ELO_START, activityGrid, formatDuration, type ConceptStatus } from '@/lib/metrics';
import { useProgress } from '@/lib/store/hooks';

const pct = (x?: number) => (x === undefined ? '--' : `${Math.round(x * 100)}%`);
const signed = (n: number) => (n > 0 ? `+${n}` : String(n));

function Bar({ value, max, width = 20 }: { value: number; max: number; width?: number }) {
  const n = max ? Math.round((value / max) * width) : 0;
  return (
    <span className="bar">
      {'#'.repeat(n)}
      <span className="empty">{'.'.repeat(width - n)}</span>
    </span>
  );
}

const STATUS_CLASS: Record<ConceptStatus, string> = { mastered: 'pass', learned: 'accent', learning: 'warn', locked: 'dim' };
const DOW = ['S', 'M', 'T', 'W', 'T', 'F', 'S'];

export function Progress() {
  const pr = useProgress();
  if (!pr) return <div className="page dim loading">loading</div>;
  const { stats, rating, solved } = pr;

  const pathSolved = path.filter((p) => solved.has(p.slug)).length;
  const practiceSolved = practice.filter((p) => solved.has(p.slug)).length;
  const conceptById = new Map(catalog.concepts.map((c) => [c.id, c]));
  const known = pr.concepts.filter((c) => c.status === 'mastered' || c.status === 'learned');
  const ahead = pr.concepts.filter((c) => c.status === 'learning' || c.status === 'locked');
  const history = [...rating.points].reverse();
  const grid = activityGrid(stats.activity, todayDate(), 26);
  const top = Math.max(...catalog.problems.filter((p) => solved.has(p.slug)).map((p) => p.rating), 0);

  return (
    <div className="page man">
      <h2>PROGRESS</h2>
      <p className="dim">Derived from your local history. Nothing leaves this browser.</p>

      <h2>RATING</h2>
      <dl className="kv">
        <dt>rating</dt>
        <dd>
          <b className="accent">{rating.rating}</b> <span className="dim">(peak {rating.peak})</span>
        </dd>
        <dt>hardest solved</dt>
        <dd>{top ? top : '--'}</dd>
      </dl>
      <p className="dim">
        Every problem has a rating, from 400 (your first program) to 2400. Each first solve is scored like a chess game
        against it: you gain more for beating a problem rated above you, and a clean solve (no hints, first submit) is
        worth more than an assisted one. You start at {ELO_START}; K = {ELO_K}.
      </p>

      <h2>SOLVED</h2>
      <dl className="kv">
        <dt>path</dt>
        <dd>
          <Bar value={pathSolved} max={path.length} /> {pathSolved}/{path.length}
        </dd>
        <dt>practice</dt>
        <dd>
          <Bar value={practiceSolved} max={practice.length} /> {practiceSolved}/{practice.length}
        </dd>
        <dt>next</dt>
        <dd>
          {pr.next ? (
            <Link href={`/p/${pr.next.slug}`}>
              {stepLabel(pr.next)} {pr.next.title}
            </Link>
          ) : (
            <span className="pass">path complete</span>
          )}
        </dd>
      </dl>
      <table className="ls body" style={{ width: 'auto' }}>
        <tbody>
          {catalog.stages.map((st, i) => {
            const done = st.path.filter((s) => solved.has(s)).length;
            return (
              <tr key={st.id}>
                <td className="dim">{i + 1}</td>
                <td>{st.title}</td>
                <td>
                  <Bar value={done} max={st.path.length} width={10} />
                </td>
                <td className={done === st.path.length ? 'pass' : ''}>
                  {done}/{st.path.length}
                </td>
                <td className="dim">
                  {st.practice.length ? `+${st.practice.filter((s) => solved.has(s)).length}/${st.practice.length} practice` : ''}
                </td>
              </tr>
            );
          })}
        </tbody>
      </table>

      <h2>CONCEPTS</h2>
      {known.length === 0 ? (
        <p className="dim">None yet. Solve a problem and its concept shows up here.</p>
      ) : (
        <>
          <p>
            What you should be able to do now. <span className="pass">mastered</span>: you learned it, then used it
            again in a later problem. <span className="accent">learned</span>: you solved the lesson. One more problem
            that uses it makes it stick.
          </p>
          <div className="body">
            <table className="ls concepts">
              <tbody>
                {known.map((c) => {
                  const def = conceptById.get(c.id)!;
                  const intro = findEntry(def.introducedBy)!;
                  return (
                    <tr key={c.id}>
                      <td className={STATUS_CLASS[c.status]}>{c.status}</td>
                      <td className="wrap">
                        <b>{def.name}</b>{' '}
                        <span className="dim">
                          (<Link href={`/p/${intro.slug}`}>{stepLabel(intro)}</Link>, used again {c.reviewsSolved}/
                          {c.reviewsTotal})
                        </span>
                        <br />
                        {def.mastery}
                      </td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
        </>
      )}
      {ahead.length > 0 && (
        <p>
          <span className="dim">still ahead ({ahead.length}):</span>{' '}
          {ahead.map((c, i) => (
            <span key={c.id} className={STATUS_CLASS[c.status]}>
              {i > 0 && ', '}
              {conceptById.get(c.id)!.name}
            </span>
          ))}
        </p>
      )}

      <h2>HISTORY</h2>
      <div className="body">
        {history.length === 0 ? (
          <span className="dim">
            no solves yet. <Link href="/">start the path</Link>.
          </span>
        ) : (
          <table className="ls">
            <thead>
              <tr>
                <th>#</th>
                <th>problem</th>
                <th>vs</th>
                <th>score</th>
                <th>change</th>
                <th>rating</th>
                <th>time</th>
                <th>hints</th>
                <th>submits</th>
              </tr>
            </thead>
            <tbody>
              {history.map((h) => {
                const e = findEntry(h.slug)!;
                const s = stats.perProblem.get(h.slug)!;
                const d = h.after - h.before;
                return (
                  <tr key={h.slug}>
                    <td className="dim">{stepLabel(e) === 'practice' ? 'p' : stepLabel(e)}</td>
                    <td>
                      <Link href={`/p/${h.slug}`}>{e.title}</Link>
                    </td>
                    <td className="dim num">{e.rating}</td>
                    <td className="num">{h.score.toFixed(2)}</td>
                    <td className={`num ${d > 0 ? 'pass' : d < 0 ? 'fail' : 'dim'}`}>{signed(d)}</td>
                    <td className="num">{h.after}</td>
                    <td>{formatDuration(s.activeMs)}</td>
                    <td>{s.hintTiers.length ? s.hintTiers.join(',') : <span className="dim">-</span>}</td>
                    <td>
                      {s.submits}
                      {s.revealedFirst && <span className="fail"> rev</span>}
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        )}
      </div>

      <h2>NUMBERS</h2>
      <dl className="kv">
        <dt>time at the keys</dt>
        <dd>{formatDuration(stats.totalActiveMs)}</dd>
        <dt>median time to solve</dt>
        <dd>{formatDuration(stats.medianMs)}</dd>
        <dt>first-try solves</dt>
        <dd>{pct(stats.firstTryRate)}</dd>
        <dt>clean first compile</dt>
        <dd>{pct(stats.firstCompileRate)}</dd>
        <dt>no-hint solves</dt>
        <dd>{pct(stats.noHintRate)}</dd>
        <dt>solved after revealing</dt>
        <dd>{stats.revealed}</dd>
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
      <p className="dim">
        · none, + one, # two or more. Short sessions on many days beat one long one: spacing is what moves things into
        long-term memory.
      </p>
    </div>
  );
}
