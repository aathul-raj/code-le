'use client';
import Link from 'next/link';
import { dateOfDay, findEntry, isReleased, releaseDay, todayNumber } from '@/lib/schedule';
import { ProblemView } from './ProblemView';

export function ProblemPage({ slug }: { slug: string }) {
  const entry = findEntry(slug);
  const day = releaseDay(slug);
  const today = todayNumber();
  const dev = process.env.NODE_ENV !== 'production';
  if (!entry) return <div className="page">no such problem: {slug}</div>;
  if (!dev && (day === -1 || !isReleased(slug, today))) {
    return (
      <div className="page man">
        <h2>NOT YET RELEASED</h2>
        <p>
          {day === -1 ? 'This problem is not on the schedule yet.' : <>It unlocks on {dateOfDay(day)}.</>} No peeking.{' '}
          <Link href="/">today&apos;s problem</Link>
        </p>
      </div>
    );
  }
  return <ProblemView key={slug} slug={slug} isToday={day === today} />;
}
