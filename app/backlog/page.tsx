import { Backlog } from '@/components/Backlog';
import { ClientOnly } from '@/components/ClientOnly';

export const metadata = { title: 'backlog - code-le' };

export default function Page() {
  return (
    <ClientOnly>
      <Backlog />
    </ClientOnly>
  );
}
