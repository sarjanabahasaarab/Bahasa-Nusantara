#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/pengujian/os/uji_fs_superblock_v2.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock-v2.c" \
  -o "$BUILD/uji-fs-superblock-v2"
"$BUILD/uji-fs-superblock-v2"
