// Shapes produced by scripts/build-content.ts and consumed by the app.
import type { ProgTest } from './runner/protocol';

export type Kind = 'fn' | 'prog';

export interface ProblemEntry {
  slug: string;
  title: string;
  summary: string;
  kind: Kind;
  topics: string[];
  difficulty: number;
  minutes: number;
}

export interface Catalog {
  epoch: string;
  /** In schedule order: problems[n] is day n. */
  problems: ProblemEntry[];
  /** Present in content/ but not yet in schedule.json. Reachable in dev only. */
  unscheduled: ProblemEntry[];
  refs: { slug: string; title: string; summary: string }[];
  version: string;
}

export interface HintContent {
  tier: number;
  title: string;
  html: string;
}

export interface ProblemContent extends ProblemEntry {
  html: string;
  starter: string;
  harness?: string;
  header?: string;
  tests?: ProgTest[];
  hints: HintContent[];
  refs: { slug: string; title: string }[];
}

export interface RefContent {
  slug: string;
  title: string;
  summary: string;
  html: string;
}
