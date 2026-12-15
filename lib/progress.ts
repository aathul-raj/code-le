// Everything the path and progress pages show, derived from the attempt log in one pass.
import { catalog, findEntry, lockState, nextOnPath } from './curriculum';
import type { ProblemEntry } from './content-types';
import { conceptProgress, globalStats, ratingHistory, type ConceptProgress, type GlobalStats, type Rating } from './metrics';
import type { Attempt } from './store/types';

export interface Progress {
  stats: GlobalStats;
  solved: Set<string>;
  rating: Rating;
  concepts: ConceptProgress[];
  next: ProblemEntry | null;
  isUnlocked: (slug: string) => boolean;
}

export function computeProgress(attempts: Attempt[]): Progress {
  const stats = globalStats(catalog.problems, attempts);
  const solved = new Set([...stats.perProblem].filter(([, s]) => s.solved).map(([slug]) => slug));
  const isUnlocked = (slug: string) => {
    const p = findEntry(slug);
    return !!p && !lockState(p, solved).locked;
  };
  return {
    stats,
    solved,
    rating: ratingHistory(catalog.problems, stats.perProblem),
    concepts: conceptProgress(catalog, stats.perProblem, isUnlocked),
    next: nextOnPath(solved),
    isUnlocked,
  };
}
