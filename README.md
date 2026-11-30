# code-le

A daily C problem. No autocomplete, no copilot, just a man page, an editor, and a
compiler. It's for keeping the skill in your own hands.

- **One problem a day** for everyone, sized for 10-30 minutes. Missed days go to your
  backlog until you solve them, and you can take them in any order.
- **Compiles and runs in your browser.** [xcc](https://github.com/tyfkda/xcc) is compiled
  to WebAssembly and vendored in `public/xcc/`. No server and no API keys. After the first
  visit it works **offline**, hints and reference pages included.
- **Hints, not answers.** Each problem has three tiers (nudge, concepts, approach) plus
  offline man-style reference pages. Every hint you open goes into your stats.
- **Stats.** Active solve time (pauses when idle or hidden), streaks, first-try and
  clean-compile rates, hint usage, per-topic medians, an activity grid, and a spoiler-free
  share string.
- **No accounts.** History lives in IndexedDB, with JSON export/import on `/about`.

## Deploy

[![Deploy with Vercel](https://vercel.com/button)](https://vercel.com/new/clone?repository-url=https://github.com/YOUR_GITHUB_USER/code-le)

Push this repo to GitHub, replace `YOUR_GITHUB_USER` above, and click the button.
There are no environment variables. Vercel runs `npm run build`, which bundles the
content and builds Next.js. No C toolchain is needed at deploy time.

## Develop

```sh
npm install
npm run dev            # http://localhost:3000   (?date=YYYY-MM-DD fakes "today" in dev)
npm test               # unit tests (metrics, store contract)
npm run validate       # every problem: host cc + ASan/UBSan, xcc, wrong.c must fail
npm run typecheck
```

## Problems

The problems live in `content/problems/<slug>/`. **Read `content/GENERATE.md` before
writing any.** It has the difficulty rubric, file layout, test rules, portability notes
for the wasm32 target, and a ready-made prompt for generating more with Claude Code.

```sh
npm run new-problem -- my-slug   # scaffold from a template
npm run validate -- my-slug      # iterate until ok
npm run schedule                 # append new problems to content/schedule.json
```

`content/schedule.json` maps day N (counted from `epoch` in local time) to a problem.
Only ever append to it. The site shows a banner when fewer than 14 unreleased problems
remain. If the pool runs out, it reruns old problems until you add more.

## Layout

```
app/                 routes: / (today) /p/[slug] /backlog /stats /ref /about
components/          ManPage, Editor (CodeMirror 6 + optional vim), TestReport, ...
lib/runner/          xcc toolchain + WASI shim (core.ts), test protocol, browser workers
lib/store/           Store interface, LocalStore (IndexedDB), MemoryStore, React hooks
lib/metrics.ts       every stat, derived from attempt event logs
content/             problems, ref pages, schedule, test harness, authoring guide
scripts/             build-content, validate, plan-schedule, new-problem, vendor-xcc
public/xcc/          cc.wasm + packed sysroot (rebuild: npm run vendor:xcc)
public/sw.js         offline service worker
```

### Moving to a hosted DB and sign-in later

All persistence goes through the async `Store` interface in `lib/store/Store.ts`, and
`getStore()` in `lib/store/index.ts` is the only place that picks an implementation.
Attempts are append-only event logs, and every metric is derived from them, so the
server stores raw events and never needs a migration for a new stat. To switch:

1. Add a `RemoteStore` that calls `/api/*` routes backed by Postgres. The tables mirror
   `lib/store/types.ts`.
2. Add Auth.js with Google, and have `getStore()` return `RemoteStore` when a session
   exists.
3. On first sign-in, call `remote.importAll(await local.exportAll())`. The merge dedupes
   events.
4. Add `RemoteStore` to the contract tests in `lib/store/store.test.ts`.

### The compiler

`npm run vendor:xcc` clones a pinned xcc commit, applies `scripts/xcc-patches/`, builds
the self-hosted `cc.wasm`, and packs headers and libc into `public/xcc/sysroot.json`.
`scripts/pack-sysroot.mjs` also patches a few header definitions; see the notes in that
file. The target is wasm32, so `int`, `long` and pointers are 32-bit, and user code
gets a 1 MiB stack.

## Credits

xcc by tyfkda (MIT), pixelarticons (MIT), Iosevka (SIL OFL).
