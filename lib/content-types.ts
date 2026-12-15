// Shapes produced by scripts/build-content.ts and consumed by the app.
import type { ProgTest } from './runner/protocol';

export type Kind = 'fn' | 'prog';

export interface ProblemEntry {
  slug: string;
  title: string;
  summary: string;
  kind: Kind;
  rating: number;
  minutes: number;
  /** Index into Catalog.stages. */
  stage: number;
  /** 1-based position on the path ("lesson 07"), or null for a practice problem. */
  step: number | null;
  introduces: string[];
  reviews: string[];
  /** How many hint tiers the problem has (used to weight the rating update). */
  hintCount: number;
}

export interface StageEntry {
  id: string;
  title: string;
  summary: string;
  /** Path problems in order. Each unlocks when the one before it is solved. */
  path: string[];
  /** Optional extra practice. Unlocks when every path problem of this stage is solved. */
  practice: string[];
}

export interface ConceptEntry {
  id: string;
  name: string;
  /** A can-do statement: what you can do once you have mastered it. */
  mastery: string;
  /** The path problem that teaches it. */
  introducedBy: string;
  /** Later problems (path or practice) that make you use it again. */
  reviewedBy: string[];
}

export interface Catalog {
  stages: StageEntry[];
  /** Every problem: path problems in path order, then practice problems by stage. */
  problems: ProblemEntry[];
  /** In the order they are introduced along the path. */
  concepts: ConceptEntry[];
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
  /** The lesson: the new concept, taught from scratch. */
  lessonHtml?: string;
  takeaway?: string;
  reading: { title: string; url: string }[];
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
