'use client';
import { POOL_WARN_DAYS, catalog, poolRemaining, todayNumber } from '@/lib/schedule';
import { Icon } from './Icon';

/** Reminds the maintainer to write more problems before the pool runs dry. */
export function PoolBanner() {
  const left = poolRemaining(todayNumber());
  if (catalog.problems.length === 0) {
    return (
      <div className="banner loud" role="status">
        <Icon name="warning-diamond" /> no problems scheduled. add some to content/schedule.json
      </div>
    );
  }
  if (left >= POOL_WARN_DAYS) return null;
  const loud = left < 0;
  return (
    <div className={`banner${loud ? ' loud' : ''}`} role="status">
      <Icon name="warning-diamond" />
      {loud ? (
        <span>
          problem pool exhausted {-left} day{left === -1 ? '' : 's'} ago. today is a <b>rerun</b>. generate more:
          see <code>content/GENERATE.md</code>
        </span>
      ) : (
        <span>
          pool: <b>{left}</b> day{left === 1 ? '' : 's'} of new problems left. generate more:{' '}
          <code>content/GENERATE.md</code>
        </span>
      )}
    </div>
  );
}
