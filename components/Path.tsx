'use client';
import Link from 'next/link';
import type { ProblemEntry } from '@/lib/content-types';
import { catalog, conceptName, findEntry, path, stepLabel } from '@/lib/curriculum';
import type { AttemptStats } from '@/lib/metrics';
import type { Progress } from '@/lib/progress';
import { useProgress } from '@/lib/store/hooks';
import { Icon } from './Icon';

type Status = 'ok' | 'next' | 'wip' | 'rev' | 'open' | 'lock';
const STATUS_CLASS: Record<Status, string> = { ok: 'pass', next: 'accent', wip: 'warn', rev: 'fail', open: '', lock: 'dim' };

function statusOf(p: ProblemEntry, s: AttemptStats | undefined, pr: Progress): Status {
  if (s?.solved) return 'ok';
  if (!pr.isUnlocked(p.slug)) return 'lock';
  if (pr.next?.slug === p.slug) return 'next';
  if (s?.revealedFirst) return 'rev';
  if (s?.opened) return 'wip';
  return 'open';
}

function Row({ p, pr }: { p: ProblemEntry; pr: Progress }) {
  const st = statusOf(p, pr.stats.perProblem.get(p.slug), pr);
  const locked = st === 'lock';
  const what = p.step !== null ? p.introduces.map(conceptName).join(', ') : p.summary;
  return (
    <tr className={locked ? 'locked' : undefined}>
      <td className="dim">{p.step !== null ? stepLabel(p) : '--'}</td>
      <td className={STATUS_CLASS[st]}>{locked ? <Icon name="lock" label="locked" /> : st}</td>
      <td>{locked ? <span className="dim">{p.title}</span> : <Link href={`/p/${p.slug}`}>{p.title}</Link>}</td>
      <td className={`wrap${locked ? ' dim' : ''}`}>{what}</td>
      <td className="dim num">{p.rating}</td>
    </tr>
  );
}

export function Path() {
  const pr = useProgress();
  if (!pr) return <div className="page dim loading">loading</div>;
  const pathSolved = path.filter((p) => pr.solved.has(p.slug)).length;

  return (
    <div className="page man">
      <div className="man-head">
        <span>CODE-LE(7)</span>
        <span className="mid">learn C by doing</span>
        <span>CODE-LE(7)</span>
      </div>

      <h2>NAME</h2>
      <p>
        <b>code-le</b> - learn C from your first <code>printf</code> to a bytecode interpreter, one solved problem at a
        time
      </p>

      <h2>DESCRIPTION</h2>
      <p>
        {path.length} problems in {catalog.stages.length} stages. Each one teaches <b>one new idea</b>, explains it on
        the page, then makes you use it, along with the ideas before it. A problem unlocks when you solve the one
        before it. Solving a stage unlocks its optional practice problems.
      </p>
      <p>
        {pr.next ? (
          <Link className="btn primary" href={`/p/${pr.next.slug}`}>
            <Icon name="arrow-right" /> {pathSolved ? 'continue' : 'start'}: {stepLabel(pr.next)} {pr.next.title}
          </Link>
        ) : (
          <span className="pass">
            <Icon name="trophy" /> path complete. the practice problems are all open.
          </span>
        )}{' '}
        <span className="dim">
          {pathSolved}/{path.length} solved, rating <Link href="/progress">{pr.rating.rating}</Link>
        </span>
      </p>
      <p className="dim">
        st: <span className="accent">next</span> where you are, <span className="warn">wip</span> started,{' '}
        <span className="fail">rev</span> solution revealed, <span className="pass">ok</span> solved. The last column is
        the problem&apos;s rating.
      </p>

      {catalog.stages.map((stage, i) => {
        const items = stage.path.map((s) => findEntry(s)!);
        const extra = stage.practice.map((s) => findEntry(s)!);
        const done = items.filter((p) => pr.solved.has(p.slug)).length;
        const extraDone = extra.filter((p) => pr.solved.has(p.slug)).length;
        return (
          <section key={stage.id}>
            <h2>
              STAGE {i + 1}: {stage.title}{' '}
              <span className={done === items.length ? 'pass' : 'dim'}>
                {done}/{items.length}
              </span>
            </h2>
            <p>{stage.summary}</p>
            <div className="body">
              <table className="ls path">
                <tbody>
                  {items.map((p) => (
                    <Row key={p.slug} p={p} pr={pr} />
                  ))}
                </tbody>
              </table>
            </div>
            {extra.length > 0 && (
              <details className="practice" open={done === items.length}>
                <summary>
                  practice <span className="dim">({extraDone}/{extra.length}, optional</span>
                  <span className="dim">
                    {done === items.length ? ')' : ', opens when this stage is solved)'}
                  </span>
                </summary>
                <div className="body">
                  <table className="ls path">
                    <tbody>
                      {extra.map((p) => (
                        <Row key={p.slug} p={p} pr={pr} />
                      ))}
                    </tbody>
                  </table>
                </div>
              </details>
            )}
          </section>
        );
      })}

      <h2>SEE ALSO</h2>
      <p>
        <Link href="/progress">progress</Link>: your rating and the concepts you have mastered.{' '}
        <Link href="/about">about</Link>: how the path is designed.
      </p>
    </div>
  );
}
