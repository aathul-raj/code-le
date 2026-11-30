// Packs xcc's headers + wasm libc into one JSON file the runner mounts as a virtual FS.
// Usage: node scripts/pack-sysroot.mjs <xcc-dir> <out-dir>
import { readFileSync, readdirSync, statSync, writeFileSync, copyFileSync, mkdirSync } from 'node:fs';
import { join, relative } from 'node:path';

const [xcc, out] = process.argv.slice(2);
mkdirSync(out, { recursive: true });

// xcc's limit macros are spelled as bare negative literals (e.g. -9223372036854775808), which C
// types as unsigned or wider than intended: INT64_MIN < 0 is false, INT_MIN is a long long.
// Patch them to the standard (-MAX - 1) spellings, and add the <stdint.h> constant macros.
const PATCHES = {
  'stdint.h': [
    [/#define INT8_MIN\s+-128/, '#define INT8_MIN     (-127 - 1)'],
    [/#define INT16_MIN\s+-32768/, '#define INT16_MIN    (-32767 - 1)'],
    [/#define INT32_MIN\s+-2147483648\b/, '#define INT32_MIN    (-2147483647 - 1)'],
    [/#define INT64_MIN\s+-9223372036854775808\b/, '#define INT64_MIN    (-9223372036854775807LL - 1)'],
    [/#define INT64_MAX\s+9223372036854775807\b(?!L)/, '#define INT64_MAX    9223372036854775807LL'],
    [/#define UINT64_MAX\s+18446744073709551615U\b(?!L)/, '#define UINT64_MAX   18446744073709551615ULL'],
    [/#define INTPTR_MIN\s+-2147483648L/, '#define INTPTR_MIN   (-2147483647L - 1)'],
    [/#define INTPTR_MIN\s+-9223372036854775808L/, '#define INTPTR_MIN   (-9223372036854775807L - 1)'],
  ],
  'limits.h': [
    [/\(-2147483648\)/g, '(-2147483647 - 1)'],
    [/#define UINT_MAX\s+\(4294967295\)/, '#define UINT_MAX   (4294967295U)'],
    [/#define LONG_MIN\s+\(-2147483647 - 1\)/, '#define LONG_MIN   (-2147483647L - 1)'],
    [/#define ULONG_MAX\s+\(4294967295\)/, '#define ULONG_MAX  (4294967295UL)'],
    [/\(-9223372036854775808LL\)/g, '(-9223372036854775807LL - 1)'],
    [/\(-9223372036854775808L\)/g, '(-9223372036854775807L - 1)'],
  ],
};
const STDINT_C = `
#ifndef INT64_C
#define INT8_C(x)    (x)
#define INT16_C(x)   (x)
#define INT32_C(x)   (x)
#define INT64_C(x)   (x ## LL)
#define UINT8_C(x)   (x)
#define UINT16_C(x)  (x)
#define UINT32_C(x)  (x ## U)
#define UINT64_C(x)  (x ## ULL)
#define INTMAX_C(x)  (x ## LL)
#define UINTMAX_C(x) (x ## ULL)
#endif
`;

function patch(rel, buf) {
  const rules = PATCHES[rel];
  if (!rules) return buf;
  let text = buf.toString('utf8');
  for (const [re, to] of rules) text = text.replace(re, to);
  if (rel === 'stdint.h') text += STDINT_C;
  return Buffer.from(text);
}

const files = {};
function walk(dir, mount) {
  for (const name of readdirSync(dir)) {
    const p = join(dir, name);
    if (statSync(p).isDirectory()) walk(p, mount);
    else {
      const rel = relative(join(xcc, 'include'), p);
      files[`${mount}/${rel}`] = patch(rel, readFileSync(p)).toString('base64');
    }
  }
}
walk(join(xcc, 'include'), '/usr/include');
for (const lib of ['wcrt0.a', 'wlibc.a']) files[`/usr/lib/${lib}`] = readFileSync(join(xcc, 'lib', lib)).toString('base64');

writeFileSync(join(out, 'sysroot.json'), JSON.stringify(files));
copyFileSync(join(xcc, 'cc.wasm'), join(out, 'cc.wasm'));
console.log(`packed ${Object.keys(files).length} sysroot files`);
