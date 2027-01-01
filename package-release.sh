#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
VERSION="$(tr -d '\r\n' < "$ROOT/VERSION")"
ZIP="KeySwitchFix-${VERSION}-Windows-x64.zip"

cd "$ROOT"
# A release always carries the language packs.
KSF_REQUIRE_LANGUAGE_PACKS=1 bash ./build-native.sh

cd dist
sha256sum -c SHA256SUMS.txt
if ! ls languages/*.kslang > /dev/null 2>&1; then
  echo "error: no language packs were built" >&2
  exit 1
fi
rm -f "$ZIP" "$ZIP.sha256"
# Keep notices in the standalone archive and leave installers outside.
test -s ../third-party/fa-pairs-NOTICE.txt
test -s ../third-party/en-pairs-NOTICE.txt
(cd "$ROOT" && python3 tools/portable.py)
unzip -t "$ZIP"
sha256sum "$ZIP" > "$ZIP.sha256"
cat "$ZIP.sha256"
