// Every stat on the site, derived from attempt event logs. Pure functions: no store access.
import type { Catalog, ProblemEntry } from './content-types';
import { addDays } from './curriculum';
import type { Attempt } from './store/types';

export interface AttemptStats {
  slug: string;
  opened: boolean;
  solved: boolean;
  gaveUp: boolean;
  /** The reference solution was revealed before the problem was solved. */
  revealedFirst: boolean;
  /** Active editing time until solved (or until now if unsolved). */
  activeMs: number;
  /** First open to solve, wall clock. */
  wallMs?: number;
  solvedAt?: number;
  solvedDate?: string;
  submits: number;
  runs: number;
  compiles: number;
  compileErrors: number;
  firstCompileOk?: boolean;
  /** Distinct hint tiers opened before solving. */
  hintTiers: number[];
  firstTry: boolean;
  loc?: number;
  /** One verdict string per submit before the solve, e.g. "PPFPP". */
  submitHistory: string[];
  lastActiveAt?: number;
}

export function attemptStats(slug: string, a: Attempt | undefined | null): AttemptStats {
  const s: AttemptStats = {
    slug,
    opened: false,
    solved: false,
    gaveUp: false,
    revealedFirst: false,
    activeMs: 0,
    submits: 0,
    runs: 0,
    compiles: 0,
    compileErrors: 0,
    hintTiers: [],
    firstTry: false,
    submitHistory: [],
  };
  if (!a) return s;
  let openedAt: number | undefined;
  const tiers = new Set<number>();
  for (const e of a.events) {
    s.lastActiveAt = e.at;
    if (e.t === 'open') {
      s.opened = true;
      openedAt ??= e.at;
    }
    if (e.t === 'gave_up') {
      s.gaveUp = true;
      if (!s.solved) s.revealedFirst = true;
    }
    if (s.solved) continue; // everything below only counts up to the first solve
    switch (e.t) {
      case 'active':
        s.activeMs += e.ms;
        break;
      case 'compile':
        s.compiles++;
        if (!e.ok) s.compileErrors++;
        s.firstCompileOk ??= e.ok;
        break;
      case 'run':
        s.runs++;
        break;
      case 'submit':
        s.submits++;
        s.submitHistory.push(e.verdicts);
        break;
      case 'hint':
        tiers.add(e.tier);
        break;
      case 'solved':
        s.solved = true;
        s.solvedAt = e.at;
        s.solvedDate = e.date;
        s.loc = e.loc;
        if (openedAt !== undefined) s.wallMs = e.at - openedAt;
        break;
    }
  }
  s.hintTiers = [...tiers].sort();
  s.firstTry = s.solved && s.submits === 1;
  return s;
}

export function median(xs: number[]): number | undefined {
  if (!xs.length) return undefined;
  const s = [...xs].sort((a, b) => a - b);
  const m = s.length >> 1;
  return s.length % 2 ? s[m] : (s[m - 1] + s[m]) / 2;
}

// ---- rating ----
//
// Each first solve is a game between you and the problem, scored with the Elo formula. The
// problem's rating is fixed; yours moves by K * (score - expected). A clean solve scores 1.
// Hints, failed submits and revealing the solution lower the score, so a heavily assisted solve
// of a problem far above you can still gain, while one at your level gains little or loses.

export const ELO_START = 400;
export const ELO_K = 80;

export function expectedScore(rating: number, problemRating: number): number {
  return 1 / (1 + 10 ** ((problemRating - rating) / 400));
}

/** How well a solve went, from 0.05 to 1. Null if not solved. */
export function solveScore(s: AttemptStats, hintCount: number): number | null {
  if (!s.solved) return null;
  let score = 1;
  const maxTier = s.hintTiers.length ? Math.max(...s.hintTiers) : 0;
  if (hintCount > 0) score -= 0.5 * Math.min(1, maxTier / hintCount);
  score -= Math.min(0.2, 0.05 * Math.max(0, s.submits - 1));
  if (s.revealedFirst) score = Math.min(score, 0.1);
  return Math.max(0.05, Math.round(score * 100) / 100);
}

export interface RatingPoint {
  slug: string;
  at: number;
  score: number;
  expected: number;
  before: number;
  after: number;
}

export interface Rating {
  rating: number;
  peak: number;
  points: RatingPoint[];
}

export function ratingHistory(entries: ProblemEntry[], perProblem: Map<string, AttemptStats>): Rating {
  const games = entries
    .map((p) => ({ p, s: perProblem.get(p.slug) }))
    .filter((g): g is { p: ProblemEntry; s: AttemptStats } => !!g.s?.solved && g.s.solvedAt !== undefined)
    .sort((a, b) => a.s.solvedAt! - b.s.solvedAt!);
  let r = ELO_START;
  let peak = r;
  const points: RatingPoint[] = [];
  for (const { p, s } of games) {
    const score = solveScore(s, p.hintCount)!;
    const expected = expectedScore(r, p.rating);
    const after = r + ELO_K * (score - expected);
    points.push({ slug: p.slug, at: s.solvedAt!, score, expected, before: Math.round(r), after: Math.round(after) });
    r = after;
    peak = Math.max(peak, r);
  }
  return { rating: Math.round(r), peak: Math.round(peak), points };
}

// ---- concepts ----
//
// A concept is "learned" once you solve the problem that introduces it, and "mastered" once you
// have also used it again, unprompted, in at least one later problem: retrieval after a delay is
// what makes it stick. A concept whose lesson you solved only after revealing the solution stays
// "learned" until a later problem confirms it.

export type ConceptStatus = 'locked' | 'learning' | 'learned' | 'mastered';

export interface ConceptProgress {
  id: string;
  status: ConceptStatus;
  reviewsSolved: number;
  reviewsTotal: number;
}

export function conceptProgress(
  catalog: Catalog,
  perProblem: Map<string, AttemptStats>,
  unlocked: (slug: string) => boolean,
): ConceptProgress[] {
  return catalog.concepts.map((c) => {
    const intro = perProblem.get(c.introducedBy);
    const reviewsSolved = c.reviewedBy.filter((s) => perProblem.get(s)?.solved).length;
    let status: ConceptStatus;
    if (intro?.solved) {
      const solidIntro = !intro.revealedFirst;
      status = reviewsSolved > 0 || (c.reviewedBy.length === 0 && solidIntro) ? 'mastered' : 'learned';
    } else status = unlocked(c.introducedBy) ? 'learning' : 'locked';
    return { id: c.id, status, reviewsSolved, reviewsTotal: c.reviewedBy.length };
  });
}

// ---- totals ----

export interface GlobalStats {
  solved: number;
  attempted: number;
  revealed: number;
  medianMs?: number;
  totalActiveMs: number;
  noHintRate?: number;
  firstTryRate?: number;
  firstCompileRate?: number;
  /** local date -> number of problems solved that day */
  activity: Record<string, number>;
  perProblem: Map<string, AttemptStats>;
}

export function perProblemStats(entries: ProblemEntry[], attempts: Attempt[]): Map<string, AttemptStats> {
  const byslug = new Map(attempts.map((a) => [a.slug, a]));
  const out = new Map<string, AttemptStats>();
  for (const p of entries) out.set(p.slug, attemptStats(p.slug, byslug.get(p.slug)));
  return out;
}

export function globalStats(entries: ProblemEntry[], attempts: Attempt[]): GlobalStats {
  const perProblem = perProblemStats(entries, attempts);
  const all = [...perProblem.values()];
  const solved = all.filter((s) => s.solved);
  const activity: Record<string, number> = {};
  for (const s of solved) if (s.solvedDate) activity[s.solvedDate] = (activity[s.solvedDate] ?? 0) + 1;
  const compiled = all.filter((s) => s.firstCompileOk !== undefined);
  const rate = (n: number, d: number) => (d ? n / d : undefined);
  return {
    solved: solved.length,
    attempted: all.filter((s) => s.opened).length,
    revealed: all.filter((s) => s.revealedFirst).length,
    medianMs: median(solved.map((s) => s.activeMs)),
    totalActiveMs: all.reduce((t, s) => t + s.activeMs, 0),
    noHintRate: rate(solved.filter((s) => s.hintTiers.length === 0).length, solved.length),
    firstTryRate: rate(solved.filter((s) => s.firstTry).length, solved.length),
    firstCompileRate: rate(compiled.filter((s) => s.firstCompileOk).length, compiled.length),
    activity,
    perProblem,
  };
}

export function formatDuration(ms: number | undefined): string {
  if (ms === undefined || !Number.isFinite(ms)) return '--:--';
  const total = Math.floor(ms / 1000);
  const h = Math.floor(total / 3600);
  const m = Math.floor((total % 3600) / 60);
  const s = total % 60;
  const mm = String(m).padStart(2, '0');
  const ss = String(s).padStart(2, '0');
  return h ? `${h}:${mm}:${ss}` : `${mm}:${ss}`;
}

/** Last `weeks` weeks of activity as rows (Sun..Sat) of [date, count] for a contribution grid. */
export function activityGrid(activity: Record<string, number>, todayDate: string, weeks = 26): [string, number][][] {
  const end = new Date(todayDate + 'T00:00:00Z');
  // Start on the Sunday `weeks - 1` weeks before this week's Sunday, so row i is weekday i.
  const start = addDays(todayDate, -end.getUTCDay() - (weeks - 1) * 7);
  const rows: [string, number][][] = Array.from({ length: 7 }, () => []);
  for (let i = 0; ; i++) {
    const d = addDays(start, i);
    if (d > addDays(todayDate, 6 - end.getUTCDay())) break;
    rows[i % 7].push([d, d > todayDate ? -1 : activity[d] ?? 0]);
  }
  return rows;
}

