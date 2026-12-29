#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
CC="${CC:-cc}"
NM="${NM:-nm}"
"$CC" -c -m64 -ffreestanding -fno-stack-protector \
  "$ROOT/src/runtime/os/arch/x86_64/native-isr-stubs.S" \
  -o "$TMP/native-isr-stubs.o"
"$NM" -g --defined-only "$TMP/native-isr-stubs.o" > "$TMP/symbols.txt"
for vector in $(seq 0 31); do
  grep -Eq "[[:space:]]nus_x86_64_isr_${vector}$" "$TMP/symbols.txt"
done
grep -Eq '[[:space:]]nus_x86_64_isr_common$' "$TMP/symbols.txt"
grep -Eq '[[:space:]]nus_x86_64_exception_stub_table$' "$TMP/symbols.txt"
printf '%s\n' 'PHASE701_NATIVE_ISR_OBJECT_OK'
