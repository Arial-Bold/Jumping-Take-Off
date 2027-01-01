#!/usr/bin/env bash
# build.sh mac-arm | mac-intel | linux | windows
# Makes one builder on Linux (x86_64) and puts it into dist/. Needs: python3 with pip, curl, cmake, ninja;
# for linux also Ubuntu 22.04's packages that .github/workflows/build.yml installs.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"; HERE=$PWD; WHAT=${1:-}; B=$HERE/build; ROOT=${ROOT:-}
case $WHAT in mac-arm) LIB=arm64;; mac-intel) LIB=x86_64;; linux) LIB=linux;; windows) LIB=win;; *) echo "build.sh mac-arm | mac-intel | linux | windows"; exit 1;; esac
V=$(tr -d ' \r\n' < version.txt); [[ $V =~ ^[0-9]+(\.[0-9]+)+$ ]] || { echo "version.txt must hold a number such as 1.3"; exit 1; }; echo "== Version $V"
mkdir -p "$B/src" "$B/out" dist

echo "== The compiler"
export PYTHONPATH=$B/py PYTHONDONTWRITEBYTECODE=1
[ -d "$B/py/ziglang" ] || python3 -m pip install --quiet --disable-pip-version-check --target "$B/py" ziglang==0.17.1
ZIG=$B/py/ziglang/zig; "$ZIG" version

echo "== The locked content"
cat content-*/content.bin.* > "$B/content.bin" || true
(cd "$B" && sha256sum -c "$HERE/content-1/SHA256SUMS") || { echo "Pieces of the content are missing or damaged. Here are $(ls content-*/content.bin.* 2>/dev/null | wc -l)."; exit 1; }

echo "== The libraries that open packed copies"
for f in third/sources/*.tar.xz; do n=$(basename "$f" .tar.xz); [ -d "$B/src/$n" ] || tar -xf "$f" -C "$B/src"; done
bash third/unpack_libs.sh "$ZIG" "$B/src" "$B/libs" "$LIB"

echo "== The builder"
case $WHAT in
mac-*)
    [ -d "$B/py/PIL" ] || python3 -m pip install --quiet --disable-pip-version-check --target "$B/py" pillow
    R=$B/rcodesign
    if [ ! -x "$R" ]; then                                     # signs without a certificate; Apple chips refuse unsigned programs
        N=apple-codesign-0.29.0-x86_64-unknown-linux-musl
        curl -fsSL --retry 3 -o "$B/rc.tgz" "https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign%2F0.29.0/$N.tar.gz"
        echo "dbe85cedd8ee4217b64e9a0e4c2aef92ab8bcaaa41f20bde99781ff02e600002  $B/rc.tgz" | sha256sum -c -
        tar -xzf "$B/rc.tgz" -C "$B" --strip-components=1 "$N/rcodesign"
    fi
    O=$B/out/$WHAT; rm -rf "$O"; mkdir -p "$O"
    bash mac/build.sh "$ZIG" "$O/program" "$B/libs" "$B/src" "$LIB"
    K=arm; [ "$WHAT" = mac-intel ] && K=intel
    python3 mac/pack.py "$O" "$O/program" $K "$B/content.bin" icon/icon_1024.png "$R" "READ ME.txt"
    cp "$O"/*.zip dist/;;
windows)
    bash windows/build.sh "$ZIG" "$B/content.bin" "$HERE/dist/Jumping-Take-Off-Windows-v$V.exe" "$B/libs" "$B/src";;
linux)
    O=$B/out/linux; rm -rf "$O"; mkdir -p "$O"
    bash linux/build.sh "$ZIG" "$O/program" "$B/libs" "$B/src" "$ROOT"
    python3 linux/pack.py "$O" "$ROOT" "$O/program" "$B/content.bin" windows/icon.png "$ZIG"
    cp "$O/Jumping-Take-Off-Linux-v$V.AppImage" dist/;;
esac
ls -l dist
