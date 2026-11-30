import { describe, expect, it } from 'vitest';
import { activityGrid, attemptStats, formatDuration, globalStats, shareText } from './metrics';
import { catalog, dateOfDay } from './schedule';
import type { Attempt, AttemptEvent } from './store/types';

const at = (date: string, h = 12) => Date.parse(`${date}T${String(h).padStart(2, '0')}:00:00`);
const slugOf = (day: number) => catalog.problems[day].slug;

function solvedOn(day: number, date: string, extra: AttemptEvent[] = []): Attempt {
  const t = at(date);
  return {
    slug: slugOf(day),
    updatedAt: t,
    events: [
      { t: 'open', at: t - 60_000 },
      { t: 'active', at: t - 30_000, ms: 30_000 },
      ...extra,
      { t: 'submit', at: t, passed: 4, total: 4, verdicts: 'PPPP' },
      { t: 'solved', at: t + 1, date, loc: 12 },
    ],
  };
}

describe('attemptStats', () => {
  it('counts only up to the first solve', () => {
    const a = solvedOn(0, dateOfDay(0), [
      { t: 'compile', at: 1, ok: false, errors: 2, warnings: 0 },
      { t: 'compile', at: 2, ok: true, errors: 0, warnings: 0 },
      { t: 'hint', at: 3, tier: 1 },
      { t: 'submit', at: 4, passed: 2, total: 4, verdicts: 'PFPF' },
    ]);
    a.events.push({ t: 'active', at: Date.now(), ms: 999_999 }, { t: 'hint', at: Date.now(), tier: 2 });
    const s = attemptStats(a.slug, a);
    expect(s.solved).toBe(true);
    expect(s.activeMs).toBe(30_000);
    expect(s.submits).toBe(2);
    expect(s.firstTry).toBe(false);
    expect(s.firstCompileOk).toBe(false);
    expect(s.compileErrors).toBe(1);
    expect(s.hintTiers).toEqual([1]);
    expect(s.submitHistory).toEqual(['PFPF', 'PPPP']);
  });

  it('handles a missing attempt', () => {
    expect(attemptStats('x', undefined)).toMatchObject({ opened: false, solved: false, activeMs: 0 });
  });
});

describe('globalStats', () => {
  it('computes streaks from solving the daily on its release date', () => {
    const attempts = [
      solvedOn(0, dateOfDay(0)),
      solvedOn(1, dateOfDay(1)),
      solvedOn(2, dateOfDay(3)), // solved late: keeps backlog clean but breaks the streak
    ];
    const s = globalStats(catalog.problems, attempts, 3);
    expect(s.solved).toBe(3);
    expect(s.longestStreak).toBe(2);
    expect(s.streak).toBe(0);
    expect(s.backlog).toBe(1); // day 3 itself is unsolved
    expect(s.activity[dateOfDay(3)]).toBe(1);
  });

  it("doesn't break the streak just because today isn't solved yet", () => {
    const s = globalStats(catalog.problems, [solvedOn(0, dateOfDay(0)), solvedOn(1, dateOfDay(1))], 2);
    expect(s.streak).toBe(2);
  });
});

describe('formatting', () => {
  it('formats durations', () => {
    expect(formatDuration(0)).toBe('00:00');
    expect(formatDuration(872_000)).toBe('14:32');
    expect(formatDuration(3_723_000)).toBe('1:02:03');
    expect(formatDuration(undefined)).toBe('--:--');
  });

  it('builds a spoiler-free share string', () => {
    const a = solvedOn(0, dateOfDay(0), [{ t: 'submit', at: 5, passed: 3, total: 4, verdicts: 'PPTP' }]);
    expect(shareText('#001', 'itoa_base', attemptStats(a.slug, a), 3)).toBe(
      ['code-le #001  itoa_base  00:30', 'hints 0/3  submits 2', '[##~#] 3/4', '[####] 4/4'].join('\n'),
    );
  });
});

describe('activityGrid', () => {
  it('puts each date in its weekday row and marks future days', () => {
    const rows = activityGrid({ '2026-11-16': 1 }, '2026-11-16', 4); // a Monday
    expect(rows.every((r) => r.length === 4)).toBe(true);
    const monday = rows[1];
    expect(monday[monday.length - 1]).toEqual(['2026-11-16', 1]);
    expect(rows[2][3][1]).toBe(-1); // Tuesday is in the future
    expect(rows[0][0][0]).toBe('2026-10-25'); // first cell is a Sunday
  });
});
