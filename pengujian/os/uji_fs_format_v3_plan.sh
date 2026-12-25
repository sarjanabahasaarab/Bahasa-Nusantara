#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_format_v3_plan.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  -o "$BUILD/uji-fs-format-v3-plan"
"$BUILD/uji-fs-format-v3-plan"
echo "[LULUS] Perencana layout metadata filesystem v3 (tanpa I/O destruktif)."
