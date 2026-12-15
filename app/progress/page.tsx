import { ClientOnly } from '@/components/ClientOnly';
import { Progress } from '@/components/Progress';

export const metadata = { title: 'progress - code-le' };

export default function Page() {
  return (
    <ClientOnly>
      <Progress />
    </ClientOnly>
  );
}
