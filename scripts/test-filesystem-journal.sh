#!/usr/bin/env sh
set -eu
CC="${CC:-cc}"
OUT="${TMPDIR:-/tmp}/nusantara-fs-journal-test-$$"
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic \
  src/runtime/os/components/09-block-device-io.c \
  src/runtime/os/components/09-filesystem-journal.c \
  pengujian/os/uji_filesystem_journal.c -o "$OUT"
"$OUT"
echo "[LULUS] Uji jurnal filesystem v1"
