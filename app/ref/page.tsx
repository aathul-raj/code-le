import Link from 'next/link';
import catalog from '@/generated/catalog.json';

export const metadata = { title: 'ref - code-le' };

export default function Page() {
  return (
    <div className="page man">
      <h2>REFERENCE</h2>
      <p>
        Offline reference pages, linked from each problem&apos;s SEE ALSO section. <span className="dim">$ apropos .</span>
      </p>
      <table className="ls body" style={{ width: 'auto' }}>
        <tbody>
          {catalog.refs.map((r) => (
            <tr key={r.slug}>
              <td>
                <Link href={`/ref/${r.slug}`}>{r.title}</Link>
              </td>
              <td className="wrap">- {r.summary}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}
