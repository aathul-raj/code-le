'use client';
import { useEffect, useState } from 'react';

/** Everything here depends on the local date and IndexedDB, so skip SSR output for it. */
export function ClientOnly({ children, fallback }: { children: React.ReactNode; fallback?: React.ReactNode }) {
  const [mounted, setMounted] = useState(false);
  useEffect(() => setMounted(true), []);
  return mounted ? <>{children}</> : <>{fallback ?? <div className="page dim loading">loading</div>}</>;
}
