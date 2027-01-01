#!/usr/bin/env bash
# release.sh: checks the update files and puts the four builders (in dist/) and the update files into a draft release on GitHub.
# A draft is seen only by people who can change this repository, until someone presses Publish.
# release.sh check: everything except the release itself.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
V=$(tr -d ' \r\n' < version.txt); T=v$V; U=update/PropellerArena-update.txt; C=dist/PropellerArena-update.bin
stop() { echo "::error::$*"; exit 1; }
[[ $V =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || stop "version.txt must hold a number such as 1.3."

echo "== The update files"
mkdir -p dist; cat content-*/content.bin.* > "$C"
[ "$(sha256sum < "$C" | cut -d' ' -f1)" = "$(cut -d' ' -f1 content-1/SHA256SUMS)" ] || stop "Pieces of the content are missing or damaged."
[ -f "$U" ] || stop "$U is missing."
python3 update/sign.py check "$C" "$U" "$V" || stop "$U doesn't belong to this content and version, or its signature is wrong."
cp "$U" dist/

echo "== The builders"
F=("Jumping-Take-Off-Mac-Apple-Silicon-v$V.zip" "Jumping-Take-Off-Mac-Intel-v$V.zip" "Jumping-Take-Off-Linux-v$V.AppImage" "Jumping-Take-Off-Windows-v$V.exe")
A=(); for f in "${F[@]}"; do [ -s "dist/$f" ] || stop "dist/$f is missing."; A+=("dist/$f"); done        # (no spaces or brackets: GitHub turns them into dots)
A+=("$C" "dist/PropellerArena-update.txt"); printf 'ok  %s\n' "${F[@]}"
[ "${1:-}" = check ] && exit 0

echo "== The draft release $T"
S=$(gh release view "$T" --json isDraft --jq .isDraft 2>/dev/null || echo none)
case $S in
false) echo "::notice::$T is already published, so its files stay as they are. For a new release, raise the number in version.txt."; exit 0;;
true) gh release delete "$T" --yes;;                    # a draft of an earlier run: made again, its text comes from release-notes.md
esac
gh release create "$T" --draft --target "$GITHUB_SHA" --title "Jumping Take Off $V" --notes-file release-notes.md "${A[@]}"
echo "The draft $T is ready under Releases. Check it there and press Publish."
