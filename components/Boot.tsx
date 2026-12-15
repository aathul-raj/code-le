'use client';
// Client-side bootstrapping shared by every page: theme, service worker, '?' key help.
import { useEffect, useState } from 'react';
import { useSettings } from '@/lib/store/hooks';
import { catalog } from '@/lib/curriculum';
import { Keys } from './Keys';

export function Boot() {
  const [settings] = useSettings();
  const [help, setHelp] = useState(false);

  useEffect(() => {
    const root = document.documentElement;
    if (settings.theme === 'system') root.removeAttribute('data-theme');
    else root.setAttribute('data-theme', settings.theme);
  }, [settings.theme]);

  useEffect(() => {
    if (process.env.NODE_ENV !== 'production' || !('serviceWorker' in navigator)) return;
    // The version in the URL makes every content/compiler change install a fresh worker.
    navigator.serviceWorker.register(`/sw.js?v=${catalog.version}`).catch(() => {});
  }, []);

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      const t = e.target as HTMLElement;
      if (t.closest('input, textarea, select, .cm-editor')) return;
      if (e.key === '?') setHelp((h) => !h);
      if (e.key === 'Escape') setHelp(false);
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, []);

  if (!help) return null;
  return (
    <div className="overlay" onClick={() => setHelp(false)}>
      <div className="box man" onClick={(e) => e.stopPropagation()}>
        <div className="h2">KEYS</div>
        <Keys />
        <p className="dim">esc or ? to close</p>
      </div>
    </div>
  );
}
