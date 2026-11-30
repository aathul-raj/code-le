import { ClientOnly } from '@/components/ClientOnly';
import { Stats } from '@/components/Stats';

export const metadata = { title: 'stats - code-le' };

export default function Page() {
  return (
    <ClientOnly>
      <Stats />
    </ClientOnly>
  );
}
