import catalog from '@/generated/catalog.json';
import { ClientOnly } from '@/components/ClientOnly';
import { ProblemPage } from '@/components/ProblemPage';

export const dynamicParams = false;

export function generateStaticParams() {
  return [...catalog.problems, ...catalog.unscheduled].map((p) => ({ slug: p.slug }));
}

export async function generateMetadata({ params }: { params: Promise<{ slug: string }> }) {
  const { slug } = await params;
  const p = [...catalog.problems, ...catalog.unscheduled].find((x) => x.slug === slug);
  return { title: p ? `${p.title} - code-le` : 'code-le' };
}

export default async function Page({ params }: { params: Promise<{ slug: string }> }) {
  const { slug } = await params;
  return (
    <ClientOnly>
      <ProblemPage slug={slug} />
    </ClientOnly>
  );
}
