#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cd "$ROOT"
npx tsx scripts/build-system-seed.ts "$BUILD/nusantara-system-seed.cpio"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I src/runtime/os/components \
 pengujian/os/uji_system_seed_archive_fase645.c \
 src/runtime/os/components/09-initramfs-newc.c -o "$BUILD/uji-seed"
"$BUILD/uji-seed" "$BUILD/nusantara-system-seed.cpio"
