#!/bin/sh
# Rebuilds the in-browser C compiler (tyfkda/xcc, wasm target) into public/xcc/.
# Only needed when bumping xcc; the output is committed so Vercel never runs this.
#
#   npm run vendor:xcc            # uses XCC_REF below
#   XCC_REF=<sha> npm run vendor:xcc
#
# Needs: git, a host C compiler, make, node. llvm-ar is required by xcc's libc build;
# if it isn't on PATH we fetch zig (which bundles it) into a local venv.
set -eu

XCC_REF="${XCC_REF:-659a1773f20499864a8c3fdc7cd25cb506092bc1}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
V="$ROOT/.vendor"
mkdir -p "$V/bin"

if [ ! -d "$V/xcc/.git" ]; then
  git clone -q https://github.com/tyfkda/xcc.git "$V/xcc"
fi
git -C "$V/xcc" fetch -q --depth 1 origin "$XCC_REF" 2>/dev/null || true
git -C "$V/xcc" checkout -q -f "$XCC_REF"
for p in "$ROOT"/scripts/xcc-patches/*.patch; do
  [ -e "$p" ] && git -C "$V/xcc" apply "$p"
done

if ! command -v llvm-ar >/dev/null 2>&1 && [ ! -x "$V/bin/llvm-ar" ]; then
  echo "llvm-ar not found; installing zig into $V/zigenv to provide it"
  python3 -m venv "$V/zigenv"
  "$V/zigenv/bin/pip" install -q --disable-pip-version-check ziglang
  printf '#!/bin/sh\nexec "%s/zigenv/bin/python" -m ziglang ar "$@"\n' "$V" > "$V/bin/llvm-ar"
  chmod +x "$V/bin/llvm-ar"
fi

cd "$V/xcc"
PATH="$V/bin:$PATH" make -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" wcc wcc-gen2

node "$ROOT/scripts/pack-sysroot.mjs" "$V/xcc" "$ROOT/public/xcc"
echo "$XCC_REF" > "$ROOT/public/xcc/VERSION"
echo "xcc $XCC_REF -> public/xcc/"
