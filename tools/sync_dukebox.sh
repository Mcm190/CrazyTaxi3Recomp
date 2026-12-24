#!/bin/bash
# Replaces dukebox/ with what is committed in a Dukebox checkout (default: ../Dukebox).
set -euo pipefail
cd "$(dirname "$0")/.."
SRC=${1:-../Dukebox}
[ -z "$(git -C "$SRC" status --porcelain)" ] || { echo "$SRC has changes that are not committed" >&2; exit 1; }
git rm -rq --cached --ignore-unmatch dukebox
rm -rf dukebox && mkdir dukebox
git -C "$SRC" archive HEAD | tar -x -C dukebox
git -C "$SRC" rev-parse HEAD > dukebox/REVISION
git add dukebox
echo "dukebox: $(cat dukebox/REVISION)"
