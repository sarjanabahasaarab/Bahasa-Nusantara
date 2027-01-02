#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
 -I"$ROOT/src/runtime/os/arch/x86_64" \
 "$ROOT/src/runtime/os/arch/x86_64/native-idt.c" \
 "$ROOT/pengujian/os/uji_native_idt_identity_address_fase754.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE754_NATIVE_IDT_IDENTITY_ADDRESS_OK'
