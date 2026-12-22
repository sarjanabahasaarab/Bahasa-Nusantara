#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/network/ipv4.c" \
  "$ROOT/pengujian/os/uji_network_ipv4_native.c" \
  -o "$BUILD/uji-network-ipv4"
"$BUILD/uji-network-ipv4"
