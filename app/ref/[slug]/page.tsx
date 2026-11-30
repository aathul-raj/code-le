import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import Link from 'next/link';
import catalog from '@/generated/catalog.json';
import type { RefContent } from '@/lib/content-types';

export const dynamicParams = false;

export function generateStaticParams() {
  return catalog.refs.map((r) => ({ slug: r.slug }));
}

function load(slug: string): RefContent {
  return JSON.parse(readFileSync(join(process.cwd(), 'public/content/ref', `${slug}.json`), 'utf8'));
}

export async function generateMetadata({ params }: { params: Promise<{ slug: string }> }) {
  const { slug } = await params;
  return { title: `${load(slug).title} - code-le` };
}

export default async function Page({ params }: { params: Promise<{ slug: string }> }) {
  const { slug } = await params;
  const ref = load(slug);
  const name = ref.title.toUpperCase();
  return (
    <div className="page man">
      <div className="man-head">
        <span>{name}</span>
        <span className="mid">code-le reference</span>
        <span>{name}</span>
      </div>
      <h2>NAME</h2>
      <p>
        <b>{ref.title.replace(/\(.*\)$/, '')}</b> - {ref.summary}
      </p>
      <div dangerouslySetInnerHTML={{ __html: ref.html }} />
      <div className="man-foot">
        <Link href="/ref">ref index</Link>
        <span />
        <span>{name}</span>
      </div>
    </div>
  );
}
