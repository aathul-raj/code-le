import { About } from '@/components/About';
import { ClientOnly } from '@/components/ClientOnly';

export const metadata = { title: 'about - code-le' };

export default function Page() {
  return (
    <ClientOnly>
      <About />
    </ClientOnly>
  );
}
