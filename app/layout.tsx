import type { Metadata, Viewport } from 'next';
import Link from 'next/link';
import '@fontsource/iosevka/400.css';
import '@fontsource/iosevka/700.css';
import './globals.css';
import { Boot } from '@/components/Boot';
import { Nav } from '@/components/Nav';

export const metadata: Metadata = {
  title: 'code-le',
  description: 'Learn C by doing: a gated path of problems from your first printf to an interpreter. No autocomplete, no copilot, just you and the compiler.',
  icons: { icon: '/favicon.svg' },
};

export const viewport: Viewport = {
  themeColor: '#121212',
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="en">
      <body>
        <div className="shell">
          <header className="topbar">
            <Link href="/" className="brand">
              code-le<span className="cursor">&nbsp;</span>
            </Link>
            <span className="dim">learn C by doing</span>
            <Nav />
          </header>
          <main className="main">{children}</main>
        </div>
        <Boot />
      </body>
    </html>
  );
}
