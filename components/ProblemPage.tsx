'use client';
import Link from 'next/link';
import { DEV_UNLOCK, catalog, findEntry, lockState, stepLabel } from '@/lib/curriculum';
import { useProgress } from '@/lib/store/hooks';
import { ProblemView } from './ProblemView';

export function ProblemPage({ slug }: { slug: string }) {
  const entry = findEntry(slug);
  const pr = useProgress();
  if (!entry) return <div className="page">no such problem: {slug}</div>;
  if (!pr) return <div className="page dim loading">loading</div>;
  const lock = lockState(entry, pr.solved);
  if (lock.locked && !DEV_UNLOCK) {
    return (
      <div className="page man">
        <h2>LOCKED</h2>
        <p>
          {entry.step !== null ? (
            <>
              <b>{entry.title}</b> builds on the problem before it.
            </>
          ) : (
            <>
              <b>{entry.title}</b> is practice for stage {entry.stage + 1}, {catalog.stages[entry.stage].title}. It opens
              when every problem in that stage is solved.
            </>
          )}{' '}
          Solve{' '}
          <Link href={`/p/${lock.needs.slug}`}>
            {stepLabel(lock.needs)} {lock.needs.title}
          </Link>{' '}
          first.
        </p>
        <p>
          <Link href="/">back to the path</Link>
        </p>
      </div>
    );
  }
  return <ProblemView key={slug} slug={slug} devUnlocked={lock.locked} />;
}
