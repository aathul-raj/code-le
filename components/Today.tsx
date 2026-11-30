'use client';
import Link from 'next/link';
import { dayLabel, problemForDay, releaseDay, todayNumber } from '@/lib/schedule';
import { PoolBanner } from './PoolBanner';
import { ProblemView } from './ProblemView';

export function Today() {
  const info = problemForDay(todayNumber());
  if (!info) {
    return (
      <>
        <PoolBanner />
        <div className="page">nothing scheduled.</div>
      </>
    );
  }
  return (
    <>
      <PoolBanner />
      {info.rerun && (
        <div className="banner">
          rerun of {dayLabel(releaseDay(info.problem.slug))}{' '}
          <Link href={`/p/${info.problem.slug}`}>{info.problem.title}</Link>. New problems arrive when the pool is
          refilled.
        </div>
      )}
      <ProblemView key={info.problem.slug} slug={info.problem.slug} isToday />
    </>
  );
}
