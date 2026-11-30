import type { Attempt, AttemptEvent, ExportBlob, Profile, Settings } from './types';

/**
 * The only way UI code touches persistence. Everything is async on purpose: today it is
 * IndexedDB, later it can be an HTTP API (RemoteStore) without changing a single caller.
 *
 * Swapping in a hosted DB + Google sign-in:
 *   1. implement RemoteStore against /api/* (Auth.js session -> user id = Profile.id)
 *   2. return it from getStore() in ./index.ts when a session exists
 *   3. on first sign-in, importAll(await localStore.exportAll()) to upload history
 */
export interface Store {
  getProfile(): Promise<Profile>;
  getSettings(): Promise<Settings>;
  saveSettings(s: Settings): Promise<void>;
  getAttempt(slug: string): Promise<Attempt | undefined>;
  listAttempts(): Promise<Attempt[]>;
  appendEvents(slug: string, events: AttemptEvent[]): Promise<void>;
  saveDraft(slug: string, draft: string): Promise<void>;
  exportAll(): Promise<ExportBlob>;
  /** Merges: events are unioned per attempt (deduped by type+timestamp), newer drafts win. */
  importAll(blob: ExportBlob): Promise<void>;
}

export function mergeAttempt(a: Attempt | undefined, b: Attempt): Attempt {
  if (!a) return b;
  const key = (e: AttemptEvent) => `${e.t}:${e.at}`;
  const seen = new Set(a.events.map(key));
  const events = [...a.events, ...b.events.filter((e) => !seen.has(key(e)))].sort((x, y) => x.at - y.at);
  const newer = b.updatedAt > a.updatedAt ? b : a;
  return { slug: a.slug, events, draft: newer.draft ?? a.draft ?? b.draft, updatedAt: Math.max(a.updatedAt, b.updatedAt) };
}

export function validateExport(x: unknown): ExportBlob {
  const b = x as ExportBlob;
  if (!b || b.app !== 'code-le' || b.schema !== 1 || !Array.isArray(b.attempts)) {
    throw new Error('not a code-le export (expected app: "code-le", schema: 1)');
  }
  return b;
}
