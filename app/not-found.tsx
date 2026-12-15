import Link from 'next/link';

export default function NotFound() {
  return (
    <div className="page man">
      <h2>ENOENT</h2>
      <p>
        No such file or directory. <Link href="/">back to the path</Link>
      </p>
    </div>
  );
}
