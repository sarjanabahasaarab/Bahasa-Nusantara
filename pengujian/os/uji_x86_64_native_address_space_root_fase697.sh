#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 "$ROOT/src/runtime/os/arch/x86_64/native-address-space-root.c" "$ROOT/pengujian/os/uji_x86_64_native_address_space_root_fase697.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE697_NATIVE_PML4_ROOT_OK'
