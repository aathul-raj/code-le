// Appends every unscheduled problem to content/schedule.json. Never reorders released days.
//
//   npm run schedule            # append and write
//   npm run schedule -- --dry   # print the plan only
//
// Greedy, per day: pick the problem whose difficulty best fits the weekday curve
// (Mon/Tue easy, Wed/Thu medium, Fri/Sat hard, Sun anything), penalising a primary
// topic seen in the last 3 days and two program-style problems in a row.
import { writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { CONTENT, loadProblem, loadSchedule, problemSlugs } from './lib/content';

const dry = process.argv.includes('--dry');
const sched = loadSchedule();
const pending = problemSlugs()
  .filter((s) => !sched.order.includes(s))
  .map((s) => loadProblem(s))
  .sort((a, b) => a.slug.localeCompare(b.slug));

// Target difficulty per weekday (0 = Sunday).
const TARGET: Record<number, number> = { 0: 3, 1: 1.5, 2: 2, 3: 3, 4: 3, 5: 4, 6: 4.5 };
const DOW = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];

const meta = new Map<string, { topic: string; kind: string }>();
for (const s of sched.order) {
  try {
    const p = loadProblem(s);
    meta.set(s, { topic: p.meta.topics[0], kind: p.meta.kind });
  } catch {}
}
for (const p of pending) meta.set(p.slug, { topic: p.meta.topics[0], kind: p.meta.kind });

const order = [...sched.order];
const epochDow = new Date(sched.epoch + 'T00:00:00Z').getUTCDay();
const added: string[] = [];

while (pending.length) {
  const day = order.length;
  const dow = (epochDow + day) % 7;
  const recent = order.slice(-3).map((s) => meta.get(s));
  const prevKind = meta.get(order[order.length - 1])?.kind;
  let best = 0;
  let bestScore = Infinity;
  pending.forEach((p, i) => {
    let score = Math.abs(p.meta.difficulty - TARGET[dow]) * 2;
    if (dow === 0) score = 0;
    if (recent.some((r) => r?.topic === p.meta.topics[0])) score += 5;
    if (p.meta.kind === 'prog' && prevKind === 'prog') score += 4;
    // Program-style problems are ~20% of the pool: aim for one about every 5 days.
    const sinceProg = [...order].reverse().findIndex((s) => meta.get(s)?.kind === 'prog');
    const gap = sinceProg === -1 ? order.length : sinceProg;
    if (p.meta.kind === 'prog') score += gap < 3 ? 3 : gap >= 4 ? -3 : 0;
    if (score < bestScore) {
      bestScore = score;
      best = i;
    }
  });
  const [p] = pending.splice(best, 1);
  order.push(p.slug);
  added.push(p.slug);
  console.log(
    `${String(day + 1).padStart(3, '0')} ${DOW[dow]}  d${p.meta.difficulty} ${p.meta.kind.padEnd(4)} ${p.meta.topics[0].padEnd(16)} ${p.slug}`,
  );
}

if (!added.length) console.log('nothing to schedule');
else if (dry) console.log(`\n(dry run) would append ${added.length}`);
else {
  writeFileSync(join(CONTENT, 'schedule.json'), JSON.stringify({ epoch: sched.epoch, order }, null, 2) + '\n');
  console.log(`\nappended ${added.length}; schedule now has ${order.length} days`);
}
