#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT"/src/runtime/os/components/*.c \
  "$ROOT/pengujian/os/uji_filesystem_namespace_io.c" \
  -o "$BUILD/uji-filesystem-namespace-io"
"$BUILD/uji-filesystem-namespace-io"
