// Persistence model. Attempts are append-only event logs; every metric is derived from
// them (lib/metrics.ts), so a future server-side store receives the raw log and nothing
// ever needs a data migration to support a new stat.

export type AttemptEvent =
  | { t: 'open'; at: number }
  /** Active editing time accumulated since the previous 'active' event. */
  | { t: 'active'; at: number; ms: number }
  | { t: 'compile'; at: number; ok: boolean; errors: number; warnings: number }
  | { t: 'run'; at: number; passed: number; total: number }
  /** verdicts: one char per test in index order: P pass, F fail, C crash, T timeout. */
  | { t: 'submit'; at: number; passed: number; total: number; verdicts: string }
  | { t: 'hint'; at: number; tier: number }
  /** date: the local calendar date of the solve, for the activity grid. */
  | { t: 'solved'; at: number; date: string; loc: number }
  | { t: 'gave_up'; at: number }
  | { t: 'reset'; at: number };

export type AttemptEventType = AttemptEvent['t'];

export interface Attempt {
  slug: string;
  events: AttemptEvent[];
  /** Latest editor contents. Not an event: overwritten freely. */
  draft?: string;
  updatedAt: number;
}

export interface Settings {
  vim: boolean;
  theme: 'system' | 'dark' | 'light';
  /** Show the reference solution automatically after solving. */
  showSolutionOnSolve: boolean;
}

export const DEFAULT_SETTINGS: Settings = { vim: false, theme: 'system', showSolutionOnSolve: true };

export interface Profile {
  /** Random local id today; becomes the account id when sign-in exists. */
  id: string;
  createdAt: number;
}

export interface ExportBlob {
  app: 'code-le';
  schema: 1;
  exportedAt: number;
  profile: Profile;
  settings: Settings;
  attempts: Attempt[];
}
