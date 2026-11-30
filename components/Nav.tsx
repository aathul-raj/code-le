'use client';
import Link from 'next/link';
import { usePathname } from 'next/navigation';

const LINKS = [
  ['/', 'today'],
  ['/backlog', 'backlog'],
  ['/stats', 'stats'],
  ['/ref', 'ref'],
  ['/about', 'about'],
] as const;

export function Nav() {
  const path = usePathname();
  const active = (href: string) => (href === '/' ? path === '/' || path.startsWith('/p/') : path.startsWith(href));
  return (
    <nav className="nav" aria-label="main">
      {LINKS.map(([href, label]) => (
        <Link key={href} href={href} aria-current={active(href) ? 'page' : undefined}>
          {label}
        </Link>
      ))}
    </nav>
  );
}
