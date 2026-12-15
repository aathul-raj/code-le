'use client';
import { useCallback, useEffect, useMemo, useState } from 'react';
import { computeProgress, type Progress } from '../progress';
import { getStore, subscribe } from './index';
import { DEFAULT_SETTINGS, type Attempt, type Settings } from './types';

function useLive<T>(read: () => Promise<T>, deps: unknown[]): T | undefined {
  const [value, setValue] = useState<T>();
  useEffect(() => {
    let alive = true;
    const load = () => read().then((v) => alive && setValue(v));
    void load();
    const off = subscribe(() => void load());
    return () => {
      alive = false;
      off();
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, deps);
  return value;
}

export function useAttempts(): Attempt[] | undefined {
  return useLive(() => getStore().listAttempts(), []);
}

export function useAttempt(slug: string): Attempt | null | undefined {
  return useLive(async () => (await getStore().getAttempt(slug)) ?? null, [slug]);
}

export function useSettings(): [Settings, (patch: Partial<Settings>) => void, boolean] {
  const s = useLive(() => getStore().getSettings(), []);
  const save = useCallback(
    (patch: Partial<Settings>) => {
      void getStore().saveSettings({ ...(s ?? DEFAULT_SETTINGS), ...patch });
    },
    [s],
  );
  return [s ?? DEFAULT_SETTINGS, save, s !== undefined];
}

/** Solved set, rating, concept mastery and stats, recomputed whenever the attempt log changes. */
export function useProgress(): Progress | null {
  const attempts = useAttempts();
  return useMemo(() => (attempts ? computeProgress(attempts) : null), [attempts]);
}
