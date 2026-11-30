'use client';
import Link from 'next/link';
import type { ProblemContent } from '@/lib/content-types';

const TIER_NAMES: Record<number, string> = { 1: 'nudge', 2: 'concepts', 3: 'approach' };

interface Props {
  problem: ProblemContent;
  label: string;
  date?: string;
  openedTiers: Set<number>;
  onOpenHint: (tier: number) => void;
}

/** The problem statement, rendered as a section 3 man page, with hints under SEE ALSO. */
export function ManPage({ problem, label, date, openedTiers, onOpenHint }: Props) {
  const name = problem.title.toUpperCase();
  return (
    <article className="man">
      <div className="man-head">
        <span>{name}(3)</span>
        <span className="mid">code-le daily problems</span>
        <span>{name}(3)</span>
      </div>

      <h2>NAME</h2>
      <p>
        <b>{problem.title}</b> - {problem.summary}
      </p>

      <div dangerouslySetInnerHTML={{ __html: problem.html }} />

      <h2>DIFFICULTY</h2>
      <p>
        {'#'.repeat(problem.difficulty)}
        <span className="dim">{'.'.repeat(5 - problem.difficulty)}</span> {problem.difficulty}/5, about{' '}
        {problem.minutes} min. <span className="dim">{problem.kind === 'fn' ? 'implement a function' : 'write a program'}</span>
        <br />
        <span className="dim">topics:</span> {problem.topics.join(', ')}
      </p>

      <h2>SEE ALSO</h2>
      <p className="dim" style={{ marginBottom: '0.5lh' }}>
        Hints unlock in order. Opening one is recorded in your stats. Everything you need is on this page, no
        internet required.
      </p>
      {problem.hints.map((h) => {
        const locked = h.tier > 1 && !openedTiers.has(h.tier - 1);
        const open = openedTiers.has(h.tier);
        return (
          <details
            key={h.tier}
            className={`hint${locked ? ' locked' : ''}`}
            open={open}
            onToggle={(e) => {
              if ((e.target as HTMLDetailsElement).open && !open) onOpenHint(h.tier);
            }}
          >
            <summary
              onClick={(e) => {
                if (locked) e.preventDefault();
              }}
              title={locked ? `open hint ${h.tier - 1} first` : undefined}
            >
              hint {h.tier}: {h.title || TIER_NAMES[h.tier]}
              {locked && <span className="dim"> (locked)</span>}
            </summary>
            {open && <div className="hint-body" dangerouslySetInnerHTML={{ __html: h.html }} />}
          </details>
        );
      })}
      {problem.refs.length > 0 && (
        <p style={{ marginTop: '0.5lh' }}>
          {problem.refs.map((r, i) => (
            <span key={r.slug}>
              {i > 0 && ', '}
              <Link className="ref" href={`/ref/${r.slug}`} target="_blank">
                {r.title}
              </Link>
            </span>
          ))}
        </p>
      )}

      <div className="man-foot">
        <span>code-le {label}</span>
        <span>{date ?? ''}</span>
        <span>{name}(3)</span>
      </div>
    </article>
  );
}
