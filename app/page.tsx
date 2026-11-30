import { ClientOnly } from '@/components/ClientOnly';
import { Today } from '@/components/Today';

export default function Page() {
  return (
    <ClientOnly>
      <Today />
    </ClientOnly>
  );
}
