#!/bin/sh
set -eu
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
PREFIX="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"
HOST="$SCRIPT_DIR/nusantara-webkit-host"
UI_ENTRY="$PREFIX/share/nusantara/ui/index.html"
if [ ! -x "$HOST" ]; then
  printf '%s\n' "Host native NUSANTARA tidak ditemukan: $HOST" >&2
  exit 2
fi
if [ ! -f "$UI_ENTRY" ]; then
  printf '%s\n' "Antarmuka NUSANTARA tidak ditemukan: $UI_ENTRY" >&2
  exit 2
fi
UI_REAL="$(realpath -e -- "$UI_ENTRY")"
UI_URI="$(python3 -c 'import pathlib,sys,urllib.parse; print("file://" + urllib.parse.quote(str(pathlib.Path(sys.argv[1]).resolve())))' "$UI_REAL")"
exec "$HOST" "$UI_URI"
