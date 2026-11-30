import { mergeAttempt, type Store } from './Store';
import { DEFAULT_SETTINGS, type Attempt, type AttemptEvent, type ExportBlob, type Profile, type Settings } from './types';

/** In-memory Store. Used in tests, and as a fallback when IndexedDB is unavailable. */
export class MemoryStore implements Store {
  private attempts = new Map<string, Attempt>();
  private settings: Settings = { ...DEFAULT_SETTINGS };
  private profile: Profile = { id: randomId(), createdAt: Date.now() };

  async getProfile() {
    return this.profile;
  }
  async getSettings() {
    return { ...this.settings };
  }
  async saveSettings(s: Settings) {
    this.settings = { ...s };
  }
  async getAttempt(slug: string) {
    const a = this.attempts.get(slug);
    return a && structuredClone(a);
  }
  async listAttempts() {
    return [...this.attempts.values()].map((a) => structuredClone(a));
  }
  async appendEvents(slug: string, events: AttemptEvent[]) {
    const a = this.attempts.get(slug) ?? { slug, events: [], updatedAt: 0 };
    a.events.push(...events);
    a.updatedAt = Date.now();
    this.attempts.set(slug, a);
  }
  async saveDraft(slug: string, draft: string) {
    const a = this.attempts.get(slug) ?? { slug, events: [], updatedAt: 0 };
    a.draft = draft;
    a.updatedAt = Date.now();
    this.attempts.set(slug, a);
  }
  async exportAll(): Promise<ExportBlob> {
    return {
      app: 'code-le',
      schema: 1,
      exportedAt: Date.now(),
      profile: this.profile,
      settings: this.settings,
      attempts: await this.listAttempts(),
    };
  }
  async importAll(blob: ExportBlob) {
    for (const a of blob.attempts) this.attempts.set(a.slug, mergeAttempt(this.attempts.get(a.slug), a));
    this.settings = { ...DEFAULT_SETTINGS, ...blob.settings };
  }
}

export function randomId(): string {
  const b = new Uint8Array(12);
  crypto.getRandomValues(b);
  return Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('');
}
