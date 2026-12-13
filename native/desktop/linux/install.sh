#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
PREFIX="${PREFIX:-/usr}"
HOST="$ROOT/build/linux-webkit/nusantara-webkit-host"
UI="$ROOT/dist"
if [ "$(id -u)" -ne 0 ]; then
  printf '%s\n' "Jalankan pemasangan dengan hak administrator (misalnya sudo)." >&2
  exit 2
fi
if [ ! -x "$HOST" ]; then
  printf '%s\n' "Host belum dibangun. Jalankan: sh native/desktop/linux/build.sh" >&2
  exit 2
fi
if [ ! -f "$UI/index.html" ]; then
  printf '%s\n' "UI belum dibangun. Jalankan: npm run build" >&2
  exit 2
fi
install -Dm755 "$HOST" "$PREFIX/lib/nusantara/nusantara-webkit-host"
install -Dm755 "$ROOT/native/desktop/linux/launch.sh" "$PREFIX/lib/nusantara/launch.sh"
mkdir -p "$PREFIX/share/nusantara/ui"
cp -a "$UI/." "$PREFIX/share/nusantara/ui/"
install -Dm644 "$ROOT/native/desktop/linux/nusantara.desktop" "$PREFIX/share/applications/nusantara.desktop"
printf 'NUSANTARA OS terpasang di %s\n' "$PREFIX"
