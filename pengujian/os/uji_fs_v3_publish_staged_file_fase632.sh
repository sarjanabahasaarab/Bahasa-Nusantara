#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_fs_v3_publish_staged_file_fase632.c" \
 "$ROOT/src/runtime/os/components/09-fs-v3-file-publish.c" \
 "$ROOT/src/runtime/os/components/09-fs-v3-install-file-stream.c" \
 "$ROOT/src/runtime/os/components/09-fs-v3-install-tree.c" \
 "$ROOT/src/runtime/os/components/09-fs-file-stage-stream.c" \
 "$ROOT/src/runtime/os/components/09-sha256.c" \
 "$ROOT/src/runtime/os/components/09-fs-v3-formatter.c" \
 "$ROOT/src/runtime/os/components/09-fs-v3-metadata-transaction.c" \
 "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
 "$ROOT/src/runtime/os/components/09-fs-superblock-v3.c" \
 "$ROOT/src/runtime/os/components/09-filesystem-journal-batch.c" \
 "$ROOT/src/runtime/os/components/09-block-device-io.c" \
 "$ROOT/src/runtime/os/components/09-inode-v2.c" \
 "$ROOT/src/runtime/os/components/09-inode-table.c" \
 "$ROOT/src/runtime/os/components/09-file-metadata.c" \
 "$ROOT/src/runtime/os/components/09-fs-mount-v3.c" \
 "$ROOT/src/runtime/os/components/09-bitmap-persistence.c" \
 "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
 "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
 "$ROOT/src/runtime/os/components/09-directory-record-v2-io.c" \
 "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
 "$ROOT/src/runtime/os/components/09-directory-record.c" \
 "$ROOT/src/runtime/os/components/09-directory-table.c" \
 "$ROOT/src/runtime/os/components/09-inode-extent-map-io.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
 "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
 "$ROOT/src/runtime/os/components/09-file-data-io.c" \
 -o "$BUILD/uji-fs-v3-publish-staged-file"
"$BUILD/uji-fs-v3-publish-staged-file"
echo "[LULUS] Staged file publication, journal commit, remount and readback."
