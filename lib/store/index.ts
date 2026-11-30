// The single place that decides which Store implementation the app uses.
import { LocalStore } from './LocalStore';
import { MemoryStore } from './MemoryStore';
import type { Store } from './Store';

type Listener = () => void;
const listeners = new Set<Listener>();

/** Wraps a Store so writes notify subscribers (React hooks re-read on change). */
function observable(inner: Store): Store {
  const notify = () => listeners.forEach((l) => l());
  const wrap =
    <A extends unknown[], R>(fn: (...a: A) => Promise<R>) =>
    async (...a: A) => {
      const r = await fn(...a);
      notify();
      return r;
    };
  return {
    getProfile: () => inner.getProfile(),
    getSettings: () => inner.getSettings(),
    getAttempt: (s) => inner.getAttempt(s),
    listAttempts: () => inner.listAttempts(),
    exportAll: () => inner.exportAll(),
    saveSettings: wrap((s) => inner.saveSettings(s)),
    appendEvents: wrap((s, e) => inner.appendEvents(s, e)),
    saveDraft: (s, d) => inner.saveDraft(s, d), // drafts change every keystroke; no fan-out
    importAll: wrap((b) => inner.importAll(b)),
  };
}

let instance: Store | null = null;

export function getStore(): Store {
  if (!instance) {
    const backend = typeof indexedDB !== 'undefined' ? new LocalStore() : new MemoryStore();
    instance = observable(backend);
  }
  return instance;
}

export function subscribe(l: Listener): () => void {
  listeners.add(l);
  return () => listeners.delete(l);
}

export type { Store } from './Store';
export * from './types';
