#!/bin/sh
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
BUILD=$(mktemp -d)
trap 'rm -rf "$BUILD"' EXIT HUP INT TERM
CC=${CC:-cc}
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT"/src/runtime/os/components/*.c \
 "$ROOT/pengujian/os/uji_filesystem_namespace_journal.c" \
 -o "$BUILD/uji-filesystem-namespace-journal"
"$BUILD/uji-filesystem-namespace-journal"
