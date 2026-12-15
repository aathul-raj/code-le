# code-le

Learn C by doing, from your first program to expert-level systems code. No
autocomplete, no copilot: a man page, a lesson, an editor and a compiler.

- **A gated path.** 41 problems in 8 stages (first programs, arrays and strings,
  pointers, integers and bits, memory, data structures, systems, expert). Each one
  introduces one new concept with a lesson and a worked example, then makes you use it.
  The next problem unlocks when you solve this one. Each stage also has practice
  problems that unlock when its path is done, 31 in all.
- **Spaced review.** Later problems reuse earlier concepts. A concept counts as
  mastered only once you've used it again in a later problem.
- **Compiles and runs in your browser.** [xcc](https://github.com/tyfkda/xcc) is compiled
  to WebAssembly and vendored in `public/xcc/`. No server and no API keys. After the first
  visit it works **offline**, hints and reference pages included.
- **Hints, not answers.** Hidden hints (nudge, then approach) plus offline man-style
  reference pages and optional further reading. Hints cost rating.
- **Progress.** `/progress` shows what you've solved and what's left, an Elo rating
  (start 400, K = 80, problems rated 400-2400; a clean run of the path ends around 2400),
  the concepts you've learned and mastered, your solve history, and an activity grid.
- **No accounts.** History lives in IndexedDB, with JSON export/import on `/about`.

## Deploy

[![Deploy with Vercel](https://vercel.com/button)](https://vercel.com/new/clone?repository-url=https://github.com/YOUR_GITHUB_USER/code-le)

Push this repo to GitHub, replace `YOUR_GITHUB_USER` above, and click the button.
There are no environment variables. Vercel runs `npm run build`, which bundles the
content and builds Next.js. No C toolchain is needed at deploy time.

## Develop

```sh
npm install
npm run dev            # http://localhost:3000   (every problem is unlocked in dev)
npm test               # unit tests (metrics, store contract)
npm run validate       # every problem: host cc + ASan/UBSan, xcc, wrong.c must fail
npm run typecheck
```

## Problems

The curriculum is `content/curriculum.json` (stages, their path and practice problems,
and the concepts with their mastery statements). The problems live in
`content/problems/<slug>/`. **Read `content/GENERATE.md` before writing any.** It covers
the learning design, the lesson format, `introduces`/`reviews`/`rating`, the file layout,
test rules, portability notes for the wasm32 target, and a prompt for extending the
curriculum with Claude Code.

```sh
npm run new-problem -- my-slug   # scaffold from a template, then add it to curriculum.json
npm run validate -- my-slug      # iterate until ok
npm run validate -- --meta       # frontmatter + curriculum checks only
```

## Layout

```
app/                 routes: / (the path) /p/[slug] /progress /ref /about
components/          Path, Progress, ManPage (lesson + statement), Editor (CodeMirror 6), ...
lib/runner/          xcc toolchain + WASI shim (core.ts), test protocol, browser workers
lib/store/           Store interface, LocalStore (IndexedDB), MemoryStore, React hooks
lib/curriculum.ts    stages, path order, gating
lib/metrics.ts       every stat, Elo and concept mastery, derived from attempt event logs
content/             curriculum, problems, ref pages, test harness, authoring guide
scripts/             build-content, validate, new-problem, vendor-xcc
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
