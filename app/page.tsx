import { ClientOnly } from '@/components/ClientOnly';
import { Path } from '@/components/Path';

export default function Page() {
  return (
    <ClientOnly>
      <Path />
    </ClientOnly>
  );
}
