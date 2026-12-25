#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_directory_record_v2_durable_io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2-durable-io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2-io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  "$ROOT/src/runtime/os/components/09-filesystem-journal-batch.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-directory-v2-durable"
"$BUILD/uji-directory-v2-durable"
echo "[LULUS] Directory v2 persisted atomically through redo journal and scoped recovery."
