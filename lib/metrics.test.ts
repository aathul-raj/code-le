import { describe, expect, it } from 'vitest';
import { catalog, lockState, nextAfter, nextOnPath, path, practice } from './curriculum';
import {
  activityGrid,
  attemptStats,
  conceptProgress,
  ELO_START,
  formatDuration,
  globalStats,
  ratingHistory,
  solveScore,
  type AttemptStats,
} from './metrics';
import { computeProgress } from './progress';
import type { Attempt, AttemptEvent } from './store/types';

let clock = Date.parse('2026-11-16T12:00:00');

/** An attempt that is solved, with optional events (hints, failed submits...) before the solve. */
function solved(slug: string, extra: AttemptEvent[] = []): Attempt {
  const t = (clock += 3_600_000);
  return {
    slug,
    updatedAt: t,
    events: [
      { t: 'open', at: t - 60_000 },
      { t: 'active', at: t - 30_000, ms: 30_000 },
      ...extra,
      { t: 'submit', at: t, passed: 4, total: 4, verdicts: 'PPPP' },
      { t: 'solved', at: t + 1, date: new Date(t).toISOString().slice(0, 10), loc: 12 },
    ],
  };
}

const stats = (a: Attempt) => attemptStats(a.slug, a);
const solvedSet = (...slugs: string[]) => new Set(slugs);

describe('attemptStats', () => {
  it('counts only up to the first solve', () => {
    const a = solved('hello', [
      { t: 'compile', at: 1, ok: false, errors: 2, warnings: 0 },
      { t: 'compile', at: 2, ok: true, errors: 0, warnings: 0 },
      { t: 'hint', at: 3, tier: 1 },
      { t: 'submit', at: 4, passed: 2, total: 4, verdicts: 'PFPF' },
    ]);
    a.events.push({ t: 'active', at: Date.now(), ms: 999_999 }, { t: 'hint', at: Date.now(), tier: 2 });
    const s = stats(a);
    expect(s.solved).toBe(true);
    expect(s.activeMs).toBe(30_000);
    expect(s.submits).toBe(2);
    expect(s.firstTry).toBe(false);
    expect(s.firstCompileOk).toBe(false);
    expect(s.compileErrors).toBe(1);
    expect(s.hintTiers).toEqual([1]);
    expect(s.submitHistory).toEqual(['PFPF', 'PPPP']);
    expect(s.revealedFirst).toBe(false);
  });

  it('marks a solution revealed before solving, but not after', () => {
    const before = solved('hello', [{ t: 'gave_up', at: 1 }]);
    const after = solved('hello');
    after.events.push({ t: 'gave_up', at: Date.now() });
    expect(stats(before).revealedFirst).toBe(true);
    expect(stats(after).revealedFirst).toBe(false);
    expect(stats(after).gaveUp).toBe(true);
  });

  it('handles a missing attempt', () => {
    expect(attemptStats('x', undefined)).toMatchObject({ opened: false, solved: false, activeMs: 0 });
  });
});

describe('solveScore', () => {
  const s = (over: Partial<AttemptStats>): AttemptStats => ({ ...attemptStats('x', undefined), solved: true, submits: 1, ...over });

  it('is 1 for a clean first-try solve and null when unsolved', () => {
    expect(solveScore(s({}), 2)).toBe(1);
    expect(solveScore(attemptStats('x', undefined), 2)).toBeNull();
  });

  it('charges for the deepest hint opened and for extra submits', () => {
    expect(solveScore(s({ hintTiers: [1] }), 2)).toBe(0.75);
    expect(solveScore(s({ hintTiers: [1, 2] }), 2)).toBe(0.5);
    expect(solveScore(s({ hintTiers: [2] }), 2)).toBe(0.5);
    expect(solveScore(s({ submits: 3 }), 2)).toBe(0.9);
    expect(solveScore(s({ submits: 50 }), 2)).toBe(0.8);
    expect(solveScore(s({ submits: 50, hintTiers: [2] }), 2)).toBe(0.3);
  });

  it('caps a solve after revealing the solution', () => {
    expect(solveScore(s({ revealedFirst: true }), 2)).toBe(0.1);
    expect(solveScore(s({ revealedFirst: true, hintTiers: [2], submits: 9 }), 2)).toBe(0.1);
  });
});

describe('ratingHistory', () => {
  it('starts at ELO_START and orders solves by time', () => {
    const empty = ratingHistory(catalog.problems, new Map());
    expect(empty.rating).toBe(ELO_START);
    expect(empty.points).toEqual([]);

    const b = solved(path[1].slug);
    const a = solved(path[0].slug); // solved later, despite being step 1
    const per = new Map([a, b].map((x) => [x.slug, stats(x)]));
    const r = ratingHistory(catalog.problems, per);
    expect(r.points.map((p) => p.slug)).toEqual([path[1].slug, path[0].slug]);
    expect(r.points[0].before).toBe(ELO_START);
    expect(r.rating).toBeGreaterThan(ELO_START);
  });

  it('moves less for an easy problem than for a hard one', () => {
    const easy = solved(path[0].slug);
    const hard = solved(path[path.length - 1].slug);
    const gain = (a: Attempt) => {
      const r = ratingHistory(catalog.problems, new Map([[a.slug, stats(a)]]));
      return r.rating - ELO_START;
    };
    expect(gain(hard)).toBeGreaterThan(gain(easy));
  });

  it('ends a clean run of the whole path in expert territory, and a hint-heavy run lower', () => {
    const clean = new Map(path.map((p) => [p.slug, stats(solved(p.slug))]));
    const hinted = new Map(path.map((p) => [p.slug, stats(solved(p.slug, [{ t: 'hint', at: 1, tier: p.hintCount }]))]));
    const rc = ratingHistory(catalog.problems, clean).rating;
    const rh = ratingHistory(catalog.problems, hinted).rating;
    expect(rc).toBeGreaterThan(2200);
    expect(rc).toBeLessThan(2800);
    expect(rh).toBeLessThan(rc);
  });
});

describe('gating', () => {
  const [p1, p2, p3] = path;

  it('opens step 1, and each later step once the one before is solved', () => {
    expect(lockState(p1, solvedSet())).toEqual({ locked: false });
    expect(lockState(p2, solvedSet())).toEqual({ locked: true, needs: p1 });
    expect(lockState(p2, solvedSet(p1.slug))).toEqual({ locked: false });
    expect(lockState(p3, solvedSet(p1.slug))).toEqual({ locked: true, needs: p2 });
  });

  it('keeps a solved problem open', () => {
    expect(lockState(p3, solvedSet(p3.slug))).toEqual({ locked: false });
  });

  it('opens a stage\'s practice only when its whole path is solved', () => {
    const p = practice[0];
    const stagePath = catalog.stages[p.stage].path;
    expect(lockState(p, solvedSet(...stagePath.slice(0, -1))).locked).toBe(true);
    expect(lockState(p, solvedSet(...stagePath))).toEqual({ locked: false });
  });

  it('points to the next path problem after a solve', () => {
    expect(nextOnPath(solvedSet())).toBe(p1);
    expect(nextAfter(p1.slug, solvedSet(p1.slug))).toBe(p2);
    expect(nextAfter(practice[0].slug, solvedSet(p1.slug, p2.slug))).toBe(p3);
    expect(nextOnPath(new Set(path.map((p) => p.slug)))).toBeNull();
  });

  it('numbers the path 1..n with every curriculum problem in the catalog', () => {
    expect(path.map((p) => p.step)).toEqual(path.map((_, i) => i + 1));
    const listed = catalog.stages.flatMap((s) => [...s.path, ...s.practice]);
    expect(new Set(listed)).toEqual(new Set(catalog.problems.map((p) => p.slug)));
  });
});

describe('conceptProgress', () => {
  const concept = catalog.concepts.find((c) => c.reviewedBy.length > 0)!;
  const status = (attempts: Attempt[], unlocked: (s: string) => boolean = () => false) => {
    const per = new Map(attempts.map((a) => [a.slug, stats(a)]));
    return conceptProgress(catalog, per, unlocked).find((c) => c.id === concept.id)!;
  };

  it('goes locked -> learning -> learned -> mastered', () => {
    expect(status([]).status).toBe('locked');
    expect(status([], (s) => s === concept.introducedBy).status).toBe('learning');
    expect(status([solved(concept.introducedBy)]).status).toBe('learned');
    const m = status([solved(concept.introducedBy), solved(concept.reviewedBy[0])]);
    expect(m.status).toBe('mastered');
    expect(m.reviewsSolved).toBe(1);
  });

  it('needs the intro solved, whatever reviews are solved', () => {
    expect(status([solved(concept.reviewedBy[0])]).status).toBe('locked');
  });

  it('masters a concept with no reviewers by a clean solve of its intro', () => {
    const lone = catalog.concepts.find((c) => c.reviewedBy.length === 0);
    if (!lone) return;
    const of = (a: Attempt) =>
      conceptProgress(catalog, new Map([[a.slug, stats(a)]]), () => true).find((c) => c.id === lone.id)!.status;
    expect(of(solved(lone.introducedBy))).toBe('mastered');
    expect(of(solved(lone.introducedBy, [{ t: 'gave_up', at: 1 }]))).toBe('learned');
  });
});

describe('computeProgress', () => {
  it('derives solved set, next problem and unlocks from the log', () => {
    const p = computeProgress([solved(path[0].slug)]);
    expect(p.solved).toEqual(new Set([path[0].slug]));
    expect(p.next).toBe(path[1]);
    expect(p.isUnlocked(path[1].slug)).toBe(true);
    expect(p.isUnlocked(path[2].slug)).toBe(false);
    expect(p.stats.solved).toBe(1);
  });
});

describe('globalStats', () => {
  it('counts solves per day', () => {
    const a = solved(path[0].slug);
    const b = solved(path[1].slug);
    const s = globalStats(catalog.problems, [a, b]);
    expect(s.solved).toBe(2);
    const days = Object.values(s.activity).reduce((x, y) => x + y, 0);
    expect(days).toBe(2);
  });
});

describe('formatting', () => {
  it('formats durations', () => {
    expect(formatDuration(0)).toBe('00:00');
    expect(formatDuration(872_000)).toBe('14:32');
    expect(formatDuration(3_723_000)).toBe('1:02:03');
    expect(formatDuration(undefined)).toBe('--:--');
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
