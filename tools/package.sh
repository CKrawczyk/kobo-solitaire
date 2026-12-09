#!/bin/sh
# Builds the copy-to-device zip: unzip onto the Kobo's USB root, eject, done.
# Usage: tools/package.sh <build-dir>   (e.g. tools/package.sh build/kobo)
set -e
# zip takes extra options from $ZIP and $ZIPOPT; don't let the caller's environment change it.
unset ZIP ZIPOPT

APP_NAME="solitaire"
BUILD_DIR="${1:-build/kobo}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$BUILD_DIR/$APP_NAME"
STAGE="$(mktemp -d)"
OUT="$ROOT/dist/$APP_NAME.zip"

[ -f "$BIN" ] || { echo "!! $BIN not found — build the fbink flavor first"; exit 1; }

mkdir -p "$STAGE/.adds/$APP_NAME/assets" "$STAGE/.adds/nm"
cp "$BIN"                                       "$STAGE/.adds/$APP_NAME/$APP_NAME"
cp "$ROOT/dist/.adds/$APP_NAME/start.sh"        "$STAGE/.adds/$APP_NAME/"
cp "$ROOT/dist/.adds/nm/$APP_NAME"              "$STAGE/.adds/nm/"
cp "$ROOT"/dist/.adds/"$APP_NAME"/assets/*      "$STAGE/.adds/$APP_NAME/assets/"
mkdir -p "$STAGE/.adds/$APP_NAME/licenses"
cp "$ROOT/LICENSE"                              "$STAGE/.adds/$APP_NAME/licenses/LICENSE-solitaire-MIT.txt"
cp "$ROOT/ACKNOWLEDGEMENTS.md"                  "$STAGE/.adds/$APP_NAME/licenses/"
cp "$ROOT/third_party/FBInk/LICENSE"            "$STAGE/.adds/$APP_NAME/licenses/LICENSE-FBInk-GPLv3.txt"
cp "$ROOT/third_party/FBInk/i2c-tools/COPYING.LGPL" "$STAGE/.adds/$APP_NAME/licenses/LICENSE-libi2c-LGPL.txt"
chmod +x "$STAGE/.adds/$APP_NAME/$APP_NAME" "$STAGE/.adds/$APP_NAME/start.sh"

rm -f "$OUT"
(cd "$STAGE" && zip -r -X "$OUT" .adds)
rm -rf "$STAGE"
echo ">> $OUT"
