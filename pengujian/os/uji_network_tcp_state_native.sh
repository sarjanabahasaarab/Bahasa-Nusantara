#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/network/tcp-state.c" \
  "$ROOT/pengujian/os/uji_network_tcp_state_native.c" \
  -o "$BUILD/uji-network-tcp-state"
"$BUILD/uji-network-tcp-state"
