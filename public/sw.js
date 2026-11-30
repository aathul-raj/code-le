// code-le service worker: makes the whole site, compiler included, work offline.
// Registered as /sw.js?v=<content version>, so every deploy that changes content installs fresh.
const VERSION = new URL(self.location.href).searchParams.get('v') || 'dev';
const CACHE = `code-le-${VERSION}`;
const STATIC = 'code-le-static'; // hashed /_next/static assets are immutable; share across versions

const NEXT_ASSET = /\/_next\/static\/[^"'\s)\\]+/g;

async function precache() {
  const manifest = await (await fetch('/sw-manifest.json', { cache: 'no-store' })).json();
  const cache = await caches.open(CACHE);
  const statics = await caches.open(STATIC);
  await cache.addAll(manifest.assets.concat(['/sw-manifest.json']));

  // Cache every route's HTML, plus the JS/CSS/fonts it references.
  const found = new Set();
  await Promise.all(
    manifest.routes.map(async (route) => {
      try {
        const res = await fetch(route, { cache: 'no-store' });
        if (!res.ok) return;
        const html = await res.clone().text();
        await cache.put(route, res);
        for (const m of html.matchAll(NEXT_ASSET)) found.add(m[0]);
      } catch {}
    }),
  );
  for (const url of [...found]) {
    if (!url.endsWith('.css')) continue;
    try {
      const css = await (await fetch(url)).text();
      for (const m of css.matchAll(NEXT_ASSET)) found.add(m[0]);
    } catch {}
  }
  await Promise.all(
    [...found].map(async (url) => {
      if (await statics.match(url)) return;
      try {
        const res = await fetch(url);
        if (res.ok) await statics.put(url, res);
      } catch {}
    }),
  );
}

self.addEventListener('install', (e) => {
  e.waitUntil(precache().then(() => self.skipWaiting()));
});

self.addEventListener('activate', (e) => {
  e.waitUntil(
    (async () => {
      for (const k of await caches.keys()) if (k !== CACHE && k !== STATIC) await caches.delete(k);
      await self.clients.claim();
    })(),
  );
});

async function networkFirst(req, cacheKey, fallback) {
  const cache = await caches.open(CACHE);
  try {
    const res = await fetch(req);
    if (res.ok) cache.put(cacheKey || req, res.clone());
    return res;
  } catch {
    const hit = await cache.match(cacheKey || req, { ignoreSearch: true });
    return hit || (fallback && (await cache.match(fallback))) || Response.error();
  }
}

self.addEventListener('fetch', (e) => {
  const req = e.request;
  if (req.method !== 'GET') return;
  const url = new URL(req.url);
  if (url.origin !== self.location.origin) return;

  if (url.pathname.startsWith('/_next/static/')) {
    e.respondWith(
      caches.open(STATIC).then(async (c) => {
        const hit = await c.match(req);
        if (hit) return hit;
        const res = await fetch(req);
        if (res.ok) c.put(req, res.clone());
        return res;
      }),
    );
    return;
  }

  // RSC payloads for client-side navigation. When offline let them fail: Next then falls
  // back to a full navigation, which is served from the HTML cache below.
  if (req.headers.get('RSC') || url.searchParams.has('_rsc')) return;

  if (req.mode === 'navigate') {
    e.respondWith(networkFirst(req, url.pathname, '/'));
    return;
  }

  // content JSON, compiler, sysroot: network first so a deploy never pairs new problems with
  // an old compiler; the precached copy is the offline fallback.
  e.respondWith(networkFirst(req));
});
