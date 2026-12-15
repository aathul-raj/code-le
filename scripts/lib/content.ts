// Reads content/ into typed objects. Shared by build-content.ts and validate.ts.
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import matter from 'gray-matter';
import type { ProgTest } from '../../lib/runner/protocol';

export const ROOT = join(import.meta.dirname, '..', '..');
export const CONTENT = join(ROOT, 'content');
export const PROBLEMS_DIR = join(CONTENT, 'problems');
export const REF_DIR = join(CONTENT, 'ref');

export interface Reading {
  title: string;
  url: string;
}

export interface ProblemMeta {
  title: string;
  summary: string;
  kind: 'fn' | 'prog';
  /** Elo-style difficulty: about 400 (first program) to 2400 (hardest). */
  rating: number;
  minutes: number;
  refs: string[];
  /** Concept ids this problem teaches (path problems only, usually one). */
  introduces: string[];
  /** Earlier concepts this problem makes you use again. */
  reviews: string[];
  /** Optional external reading, shown under FURTHER READING. */
  reading: Reading[];
  /** One sentence shown after solving: the thing to remember. */
  takeaway?: string;
}

export interface Hint {
  tier: number;
  title: string;
  markdown: string;
}

export interface LoadedProblem {
  slug: string;
  dir: string;
  meta: ProblemMeta;
  markdown: string;
  /** lesson.md: the concept, taught from scratch. Required for path problems. */
  lesson?: string;
  starter: string;
  solution: string;
  wrong: string;
  harness?: string;
  header?: string;
  tests?: ProgTest[];
  hints: Hint[];
}

export interface LoadedRef {
  slug: string;
  title: string;
  summary: string;
  markdown: string;
}

export interface Stage {
  id: string;
  title: string;
  summary: string;
  path: string[];
  practice: string[];
}

export interface Concept {
  id: string;
  name: string;
  mastery: string;
}

export interface Curriculum {
  stages: Stage[];
  concepts: Concept[];
}

const read = (p: string) => readFileSync(p, 'utf8');
const maybe = (p: string) => (existsSync(p) ? read(p) : undefined);

export function problemSlugs(): string[] {
  return readdirSync(PROBLEMS_DIR, { withFileTypes: true })
    .filter((d) => d.isDirectory() && !d.name.startsWith('_'))
    .map((d) => d.name)
    .sort();
}

export function loadProblem(slug: string): LoadedProblem {
  const dir = join(PROBLEMS_DIR, slug);
  const { data, content } = matter(read(join(dir, 'problem.md')));
  const hintsDir = join(dir, 'hints');
  const hints: Hint[] = existsSync(hintsDir)
    ? readdirSync(hintsDir)
        .filter((f) => /^\d+\.md$/.test(f))
        .sort()
        .map((f) => {
          const text = read(join(hintsDir, f));
          const m = /^#\s+(.+)\n/.exec(text);
          return {
            tier: Number(f.replace('.md', '')),
            title: m ? m[1].trim() : `hint ${f}`,
            markdown: m ? text.slice(m[0].length) : text,
          };
        })
    : [];
  const testsJson = maybe(join(dir, 'tests.json'));
  return {
    slug,
    dir,
    meta: { refs: [], introduces: [], reviews: [], reading: [], ...data } as unknown as ProblemMeta,
    markdown: content,
    lesson: maybe(join(dir, 'lesson.md')),
    starter: read(join(dir, 'starter.c')),
    solution: read(join(dir, 'solution.c')),
    wrong: read(join(dir, 'wrong.c')),
    harness: maybe(join(dir, 'harness.c')),
    header: maybe(join(dir, 'problem.h')),
    tests: testsJson ? (JSON.parse(testsJson) as ProgTest[]) : undefined,
    hints,
  };
}

export function loadRefs(): LoadedRef[] {
  if (!existsSync(REF_DIR)) return [];
  return readdirSync(REF_DIR)
    .filter((f) => f.endsWith('.md'))
    .sort()
    .map((f) => {
      const { data, content } = matter(read(join(REF_DIR, f)));
      return {
        slug: f.replace(/\.md$/, ''),
        title: String(data.title ?? f),
        summary: String(data.summary ?? ''),
        markdown: content,
      };
    });
}

export function loadCurriculum(): Curriculum {
  return JSON.parse(read(join(CONTENT, 'curriculum.json'))) as Curriculum;
}

export function testHeader(): string {
  return read(join(CONTENT, 'harness', 'test.h'));
}
