// Every stat on the site, derived from attempt event logs. Pure functions: no store access.
import type { ProblemEntry } from './content-types';
import { addDays, dateOfDay, problemForDay } from './schedule';
import type { Attempt } from './store/types';

export interface AttemptStats {
  slug: string;
  opened: boolean;
  solved: boolean;
  gaveUp: boolean;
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
    if (e.t === 'gave_up') s.gaveUp = true;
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

export interface GroupStat {
  key: string;
  solved: number;
  attempted: number;
  medianMs?: number;
}

export interface GlobalStats {
  solved: number;
  attempted: number;
  revealed: number;
  backlog: number;
  streak: number;
  longestStreak: number;
  medianMs?: number;
  fastest?: { slug: string; ms: number };
  totalActiveMs: number;
  noHintRate?: number;
  firstTryRate?: number;
  firstCompileRate?: number;
  avgSubmits?: number;
  byTopic: GroupStat[];
  byDifficulty: GroupStat[];
  /** local date -> number of problems solved that day */
  activity: Record<string, number>;
  perProblem: Map<string, AttemptStats>;
}

function group(entries: ProblemEntry[], stats: Map<string, AttemptStats>, keyOf: (p: ProblemEntry) => string[]): GroupStat[] {
  const m = new Map<string, { solved: number; attempted: number; times: number[] }>();
  for (const p of entries) {
    const st = stats.get(p.slug);
    if (!st?.opened) continue;
    for (const k of keyOf(p)) {
      const g = m.get(k) ?? { solved: 0, attempted: 0, times: [] };
      g.attempted++;
      if (st.solved) {
        g.solved++;
        g.times.push(st.activeMs);
      }
      m.set(k, g);
    }
  }
  return [...m.entries()]
    .map(([key, g]) => ({ key, solved: g.solved, attempted: g.attempted, medianMs: median(g.times) }))
    .sort((a, b) => b.attempted - a.attempted || a.key.localeCompare(b.key));
}

/** Did the user keep the streak alive on `day`? (Solved that day's daily on its date.) */
function dayKept(day: number, stats: Map<string, AttemptStats>): boolean {
  const info = problemForDay(day);
  if (!info) return false;
  const st = stats.get(info.problem.slug);
  if (!st?.solved || !st.solvedDate) return false;
  // On rerun days the problem may have been solved long ago; that still counts.
  return info.rerun ? st.solvedDate <= info.date : st.solvedDate === info.date;
}

export function globalStats(entries: ProblemEntry[], attempts: Attempt[], today: number): GlobalStats {
  const byslug = new Map(attempts.map((a) => [a.slug, a]));
  const perProblem = new Map<string, AttemptStats>();
  for (const p of entries) perProblem.set(p.slug, attemptStats(p.slug, byslug.get(p.slug)));
  // Attempts on problems no longer in the catalog still count toward totals.
  for (const a of attempts) if (!perProblem.has(a.slug)) perProblem.set(a.slug, attemptStats(a.slug, a));

  const all = [...perProblem.values()];
  const solved = all.filter((s) => s.solved);
  const releasedCount = Math.min(today + 1, entries.length);
  const releasedSlugs = entries.slice(0, releasedCount).map((p) => p.slug);

  let streak = 0;
  for (let d = today; d >= 0; d--) {
    if (dayKept(d, perProblem)) streak++;
    else if (d !== today) break; // today isn't over yet
  }
  let longest = 0;
  let run = 0;
  for (let d = 0; d <= today; d++) {
    if (dayKept(d, perProblem)) longest = Math.max(longest, ++run);
    else run = 0;
  }

  const activity: Record<string, number> = {};
  for (const s of solved) if (s.solvedDate) activity[s.solvedDate] = (activity[s.solvedDate] ?? 0) + 1;

  const times = solved.map((s) => s.activeMs);
  const fastest = solved.reduce<{ slug: string; ms: number } | undefined>(
    (best, s) => (!best || s.activeMs < best.ms ? { slug: s.slug, ms: s.activeMs } : best),
    undefined,
  );
  const compiled = all.filter((s) => s.firstCompileOk !== undefined);
  const rate = (n: number, d: number) => (d ? n / d : undefined);

  return {
    solved: solved.length,
    attempted: all.filter((s) => s.opened).length,
    revealed: all.filter((s) => s.gaveUp && !s.solved).length,
    backlog: releasedSlugs.filter((slug) => !perProblem.get(slug)?.solved).length,
    streak,
    longestStreak: longest,
    medianMs: median(times),
    fastest,
    totalActiveMs: all.reduce((t, s) => t + s.activeMs, 0),
    noHintRate: rate(solved.filter((s) => s.hintTiers.length === 0).length, solved.length),
    firstTryRate: rate(solved.filter((s) => s.firstTry).length, solved.length),
    firstCompileRate: rate(compiled.filter((s) => s.firstCompileOk).length, compiled.length),
    avgSubmits: solved.length ? solved.reduce((t, s) => t + s.submits, 0) / solved.length : undefined,
    byTopic: group(entries, perProblem, (p) => p.topics),
    byDifficulty: group(entries, perProblem, (p) => [`d${p.difficulty}`]),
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

const GLYPH: Record<string, string> = { P: '#', F: '.', C: '!', T: '~' };

/** Plain-text, spoiler-free result for pasting into chat. */
export function shareText(dayLabel: string, title: string, s: AttemptStats, hintCount: number): string {
  const lines = [
    `code-le ${dayLabel}  ${title}  ${formatDuration(s.activeMs)}`,
    `hints ${s.hintTiers.length}/${hintCount}  submits ${s.submits}${s.firstCompileOk ? '  clean first compile' : ''}`,
    ...s.submitHistory.map((v) => {
      const passed = [...v].filter((c) => c === 'P').length;
      return `[${[...v].map((c) => GLYPH[c] ?? '?').join('')}] ${passed}/${v.length}`;
    }),
  ];
  return lines.join('\n');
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

export { dateOfDay };
