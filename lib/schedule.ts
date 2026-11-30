// The global daily schedule. Day 0 is the epoch; day n is catalog.problems[n % len].
// Dates are local calendar dates ("YYYY-MM-DD"), so the day rolls over at the user's midnight.
import catalogJson from '@/generated/catalog.json';
import type { Catalog, ProblemEntry } from './content-types';

export const catalog = catalogJson as Catalog;

/** Fewer unreleased problems than this triggers the "generate more" banner. */
export const POOL_WARN_DAYS = 14;

export function toLocalDate(d: Date): string {
  const y = d.getFullYear();
  const m = String(d.getMonth() + 1).padStart(2, '0');
  const day = String(d.getDate()).padStart(2, '0');
  return `${y}-${m}-${day}`;
}

function dateToUtcMs(date: string): number {
  const [y, m, d] = date.split('-').map(Number);
  return Date.UTC(y, m - 1, d);
}

export function addDays(date: string, n: number): string {
  return new Date(dateToUtcMs(date) + n * 86_400_000).toISOString().slice(0, 10);
}

/** Whole days from the epoch to `date`. Negative before launch. */
export function dayNumber(date: string, epoch = catalog.epoch): number {
  return Math.round((dateToUtcMs(date) - dateToUtcMs(epoch)) / 86_400_000);
}

export function dateOfDay(day: number, epoch = catalog.epoch): string {
  return addDays(epoch, day);
}

/**
 * Today's local date. In development, `?date=YYYY-MM-DD` overrides it so the schedule,
 * backlog and pool banner can be exercised without touching the system clock.
 */
export function todayDate(): string {
  if (process.env.NODE_ENV !== 'production' && typeof window !== 'undefined') {
    const q = new URLSearchParams(window.location.search).get('date');
    if (q && /^\d{4}-\d{2}-\d{2}$/.test(q)) {
      try {
        sessionStorage.setItem('codele.date', q);
      } catch {}
      return q;
    }
    try {
      const s = sessionStorage.getItem('codele.date');
      if (s) return s;
    } catch {}
  }
  return toLocalDate(new Date());
}

export interface DayInfo {
  day: number;
  date: string;
  problem: ProblemEntry;
  /** True once the pool is exhausted and problems repeat. */
  rerun: boolean;
}

export function problemForDay(day: number): DayInfo | null {
  const n = catalog.problems.length;
  if (n === 0) return null;
  const d = Math.max(0, day);
  return { day: d, date: dateOfDay(d), problem: catalog.problems[d % n], rerun: d >= n };
}

export function todayNumber(): number {
  return Math.max(0, dayNumber(todayDate()));
}

/** Every distinct problem released so far, newest first, with its first release day. */
export function released(today = todayNumber()): DayInfo[] {
  const n = catalog.problems.length;
  const last = Math.min(today, n - 1);
  const out: DayInfo[] = [];
  for (let d = last; d >= 0; d--) out.push(problemForDay(d)!);
  return out;
}

/** The first day a problem was (or will be) released. */
export function releaseDay(slug: string): number {
  return catalog.problems.findIndex((p) => p.slug === slug);
}

export function isReleased(slug: string, today = todayNumber()): boolean {
  const d = releaseDay(slug);
  return d !== -1 && d <= today;
}

/** Unreleased problems left in the pool after today. */
export function poolRemaining(today = todayNumber()): number {
  return catalog.problems.length - 1 - today;
}

export function findEntry(slug: string): ProblemEntry | undefined {
  return catalog.problems.find((p) => p.slug === slug) ?? catalog.unscheduled.find((p) => p.slug === slug);
}

/** "#007" style display number (1-based). */
export function dayLabel(day: number): string {
  return '#' + String(day + 1).padStart(3, '0');
}
