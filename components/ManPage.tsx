'use client';
import Link from 'next/link';
import type { ProblemContent } from '@/lib/content-types';
import { catalog, conceptName, findEntry, stepLabel } from '@/lib/curriculum';
import { Icon } from './Icon';

const TIER_NAMES: Record<number, string> = { 1: 'nudge', 2: 'approach', 3: 'more' };

interface Props {
  problem: ProblemContent;
  label: string;
  solved: boolean;
  openedTiers: Set<number>;
  onOpenHint: (tier: number) => void;
}

/**
 * The problem as a section 3 man page. The LESSON comes first: it teaches the one new concept
 * from scratch, so the task below it never depends on something the page hasn't explained.
 */
export function ManPage({ problem, label, solved, openedTiers, onOpenHint }: Props) {
  const name = problem.title.toUpperCase();
  const stage = catalog.stages[problem.stage];
  const introducedIn = (id: string) => catalog.concepts.find((c) => c.id === id)?.introducedBy;
  return (
    <article className="man">
      <div className="man-head">
        <span>{name}(3)</span>
        <span className="mid">
          stage {problem.stage + 1}: {stage.title}
        </span>
        <span>{name}(3)</span>
      </div>

      <h2>NAME</h2>
      <p>
        <b>{problem.title}</b> - {problem.summary}
      </p>

      {problem.lessonHtml && (
        <details className="lesson" open={!solved} id="lesson">
          <summary>
            LESSON: {problem.introduces.map(conceptName).join(', ')}
            {solved && <span className="dim"> (solved. open to review)</span>}
          </summary>
          <div dangerouslySetInnerHTML={{ __html: problem.lessonHtml }} />
        </details>
      )}

      <div dangerouslySetInnerHTML={{ __html: problem.html }} />

      <h2>CONCEPTS</h2>
      <p>
        {problem.introduces.length > 0 && (
          <>
            <span className="dim">new:</span> {problem.introduces.map(conceptName).join(', ')}
            <br />
          </>
        )}
        {problem.reviews.length > 0 && (
          <>
            <span className="dim">uses again:</span>{' '}
            {problem.reviews.map((id, i) => {
              const from = findEntry(introducedIn(id) ?? '');
              return (
                <span key={id}>
                  {i > 0 && ', '}
                  {from ? (
                    <Link href={`/p/${from.slug}#lesson`} title={`taught in ${stepLabel(from)} ${from.title}`}>
                      {conceptName(id)}
                    </Link>
                  ) : (
                    conceptName(id)
                  )}
                </span>
              );
            })}
            <br />
          </>
        )}
        <span className="dim">rating</span> {problem.rating}
        <span className="dim">, about</span> {problem.minutes} min
        <span className="dim">, {problem.kind === 'fn' ? 'implement a function' : 'write a program'}</span>
      </p>

      {problem.reading.length > 0 && (
        <>
          <h2>FURTHER READING</h2>
          <p className="dim" style={{ marginBottom: 0 }}>
            Optional, and online. Everything you need to solve the problem is on this page.
          </p>
          <ul>
            {problem.reading.map((r) => (
              <li key={r.url}>
                <a href={r.url} target="_blank" rel="noreferrer">
                  {r.title}
                </a>{' '}
                <Icon name="external-link" />
              </li>
            ))}
          </ul>
        </>
      )}

      <h2>SEE ALSO</h2>
      <p className="dim" style={{ marginBottom: '0.5lh' }}>
        Hints unlock in order, and each one you open lowers the rating you gain from this problem. Try for a while
        first: struggling a little before you look is part of how this sticks.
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
        <span />
        <span>{name}(3)</span>
      </div>
    </article>
  );
}
