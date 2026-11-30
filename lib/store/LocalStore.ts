import { openDB, type DBSchema, type IDBPDatabase } from 'idb';
import { randomId } from './MemoryStore';
import { mergeAttempt, type Store } from './Store';
import { DEFAULT_SETTINGS, type Attempt, type AttemptEvent, type ExportBlob, type Profile, type Settings } from './types';

interface Schema extends DBSchema {
  attempts: { key: string; value: Attempt };
  kv: { key: string; value: unknown };
}

const DB_NAME = 'code-le';
/** Bump and add a branch in upgrade() for any structural change. */
const DB_VERSION = 1;

/** IndexedDB-backed Store: all data lives in this browser only. */
export class LocalStore implements Store {
  private db: Promise<IDBPDatabase<Schema>>;

  constructor() {
    this.db = openDB<Schema>(DB_NAME, DB_VERSION, {
      upgrade(db, oldVersion) {
        if (oldVersion < 1) {
          db.createObjectStore('attempts', { keyPath: 'slug' });
          db.createObjectStore('kv');
        }
      },
    });
  }

  async getProfile(): Promise<Profile> {
    const db = await this.db;
    let p = (await db.get('kv', 'profile')) as Profile | undefined;
    if (!p) {
      p = { id: randomId(), createdAt: Date.now() };
      await db.put('kv', p, 'profile');
    }
    return p;
  }

  async getSettings(): Promise<Settings> {
    const s = (await (await this.db).get('kv', 'settings')) as Partial<Settings> | undefined;
    return { ...DEFAULT_SETTINGS, ...s };
  }

  async saveSettings(s: Settings) {
    await (await this.db).put('kv', s, 'settings');
  }

  async getAttempt(slug: string) {
    return (await this.db).get('attempts', slug);
  }

  async listAttempts() {
    return (await this.db).getAll('attempts');
  }

  async appendEvents(slug: string, events: AttemptEvent[]) {
    const tx = (await this.db).transaction('attempts', 'readwrite');
    const a = (await tx.store.get(slug)) ?? { slug, events: [], updatedAt: 0 };
    a.events.push(...events);
    a.updatedAt = Date.now();
    await tx.store.put(a);
    await tx.done;
  }

  async saveDraft(slug: string, draft: string) {
    const tx = (await this.db).transaction('attempts', 'readwrite');
    const a = (await tx.store.get(slug)) ?? { slug, events: [], updatedAt: 0 };
    a.draft = draft;
    a.updatedAt = Date.now();
    await tx.store.put(a);
    await tx.done;
  }

  async exportAll(): Promise<ExportBlob> {
    return {
      app: 'code-le',
      schema: 1,
      exportedAt: Date.now(),
      profile: await this.getProfile(),
      settings: await this.getSettings(),
      attempts: await this.listAttempts(),
    };
  }

  async importAll(blob: ExportBlob) {
    const db = await this.db;
    const tx = db.transaction('attempts', 'readwrite');
    for (const a of blob.attempts) await tx.store.put(mergeAttempt(await tx.store.get(a.slug), a));
    await tx.done;
    await this.saveSettings({ ...DEFAULT_SETTINGS, ...blob.settings });
  }
}
