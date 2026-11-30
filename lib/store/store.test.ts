// One contract, every implementation. A future RemoteStore gets added to this list.
import 'fake-indexeddb/auto';
import { describe, expect, it } from 'vitest';
import { LocalStore } from './LocalStore';
import { MemoryStore } from './MemoryStore';
import type { Store } from './Store';

const impls: [string, () => Store][] = [
  ['MemoryStore', () => new MemoryStore()],
  ['LocalStore', () => new LocalStore()],
];

for (const [name, make] of impls) {
  describe(name, () => {
    it('appends events and keeps drafts separate', async () => {
      const s = make();
      await s.appendEvents('a', [{ t: 'open', at: 1 }]);
      await s.saveDraft('a', 'int x;');
      await s.appendEvents('a', [{ t: 'hint', at: 2, tier: 1 }]);
      const a = await s.getAttempt('a');
      expect(a?.events.map((e) => e.t)).toEqual(['open', 'hint']);
      expect(a?.draft).toBe('int x;');
      expect(await s.getAttempt('missing')).toBeUndefined();
    });

    it('persists settings with defaults', async () => {
      const s = make();
      expect((await s.getSettings()).vim).toBe(false);
      await s.saveSettings({ ...(await s.getSettings()), vim: true });
      expect((await s.getSettings()).vim).toBe(true);
    });

    it('round-trips export/import and merges without duplicating events', async () => {
      const s = make();
      await s.appendEvents('p', [{ t: 'open', at: 10 }]);
      const blob = await s.exportAll();
      blob.attempts.find((x) => x.slug === 'p')!.events.push({ t: 'solved', at: 20, date: '2026-11-16', loc: 3 });
      await s.importAll(blob);
      await s.importAll(blob);
      const a = await s.getAttempt('p');
      expect(a?.events.map((e) => e.t)).toEqual(['open', 'solved']);
      expect((await s.getProfile()).id).toMatch(/^[0-9a-f]{24}$/);
    });
  });
}
