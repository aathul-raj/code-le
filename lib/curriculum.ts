// The curriculum: stages, the gated path through them, and per-stage practice.
// Gating is mastery-based: a path problem unlocks when the one before it is solved, and a
// stage's practice problems unlock when every path problem of that stage is solved.
import catalogJson from '@/generated/catalog.json';
import type { Catalog, ProblemEntry } from './content-types';

export const catalog = catalogJson as Catalog;

/** Path problems in order: path[i].step === i + 1. */
export const path: ProblemEntry[] = catalog.problems.filter((p) => p.step !== null);
export const practice: ProblemEntry[] = catalog.problems.filter((p) => p.step === null);

const bySlug = new Map(catalog.problems.map((p) => [p.slug, p]));
const conceptById = new Map(catalog.concepts.map((c) => [c.id, c]));

export function findEntry(slug: string): ProblemEntry | undefined {
  return bySlug.get(slug);
}

export function conceptName(id: string): string {
  return conceptById.get(id)?.name ?? id;
}

/** "07" for the seventh path problem, "practice" otherwise. */
export function stepLabel(p: ProblemEntry): string {
  return p.step === null ? 'practice' : String(p.step).padStart(2, '0');
}

export type LockState =
  | { locked: false }
  /** needs: the path problem to solve first (for practice: the last unsolved one of the stage). */
  | { locked: true; needs: ProblemEntry };

export function lockState(p: ProblemEntry, solved: ReadonlySet<string>): LockState {
  if (solved.has(p.slug)) return { locked: false };
  if (p.step !== null) {
    if (p.step === 1) return { locked: false };
    const prev = path[p.step - 2];
    return solved.has(prev.slug) ? { locked: false } : { locked: true, needs: prev };
  }
  const missing = catalog.stages[p.stage].path.map((s) => bySlug.get(s)!).filter((q) => !solved.has(q.slug));
  return missing.length ? { locked: true, needs: missing[missing.length - 1] } : { locked: false };
}

/** The first unsolved path problem, or null when the path is complete. */
export function nextOnPath(solved: ReadonlySet<string>): ProblemEntry | null {
  return path.find((p) => !solved.has(p.slug)) ?? null;
}

/** Where to go after solving `slug`: the next path problem, or for practice, back to the path. */
export function nextAfter(slug: string, solved: ReadonlySet<string>): ProblemEntry | null {
  const p = bySlug.get(slug);
  if (p?.step != null && p.step < path.length) {
    const n = path[p.step];
    if (!solved.has(n.slug)) return n;
  }
  return nextOnPath(solved);
}

export function toLocalDate(d: Date): string {
  const y = d.getFullYear();
  const m = String(d.getMonth() + 1).padStart(2, '0');
  const day = String(d.getDate()).padStart(2, '0');
  return `${y}-${m}-${day}`;
}

export function todayDate(): string {
  return toLocalDate(new Date());
}

function dateToUtcMs(date: string): number {
  const [y, m, d] = date.split('-').map(Number);
  return Date.UTC(y, m - 1, d);
}

export function addDays(date: string, n: number): string {
  return new Date(dateToUtcMs(date) + n * 86_400_000).toISOString().slice(0, 10);
}

/** In development every problem opens, so content can be checked without solving the path. */
export const DEV_UNLOCK = process.env.NODE_ENV !== 'production';
