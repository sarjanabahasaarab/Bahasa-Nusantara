#!/bin/sh
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
BUILD=$(mktemp -d)
trap 'rm -rf "$BUILD"' EXIT HUP INT TERM
CC=${CC:-cc}
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT"/src/runtime/os/components/09-block-device-io.c \
 "$ROOT"/src/runtime/os/components/09-filesystem-journal.c \
 "$ROOT"/src/runtime/os/components/09-filesystem-journal-batch.c \
 "$ROOT/pengujian/os/uji_filesystem_journal_batch.c" \
 -o "$BUILD/uji-filesystem-journal-batch"
"$BUILD/uji-filesystem-journal-batch"
