#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_fs_v3_metadata_transaction.c" \
  "$ROOT/src/runtime/os/components/09-fs-v3-metadata-transaction.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  "$ROOT/src/runtime/os/components/09-filesystem-journal-batch.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-fs-v3-metadata-transaction"
"$BUILD/uji-fs-v3-metadata-transaction"
echo "[LULUS] Atomic v3 metadata transaction: bitmap + inode + directory, flush, failure replay."
