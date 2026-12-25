#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_format_v2_plan.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v2-plan.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock-v2.c" \
  -o "$BUILD/uji-fs-format-v2-plan"
"$BUILD/uji-fs-format-v2-plan"
echo "[LULUS] Perencana geometri filesystem v2 (tanpa I/O destruktif)."
