#!/bin/sh
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
BUILD=$(mktemp -d)
trap 'rm -rf "$BUILD"' EXIT HUP INT TERM
CC=${CC:-cc}
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT"/src/runtime/os/components/*.c \
  "$ROOT/pengujian/os/uji_fs_mount_directory_v2.c" \
  -o "$BUILD/uji-fs-mount-directory-v2"
"$BUILD/uji-fs-mount-directory-v2"
