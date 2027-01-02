#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
CLANG="${CLANG:-clang}"
NM="${LLVM_NM:-llvm-nm}"
"$CLANG" --target=x86_64-unknown-none-elf -std=c11 -O2 -ffreestanding -nostdinc \
  -isystem "$ROOT/src/runtime/os/freestanding-include" -fno-builtin \
  -Wall -Wextra -Werror -c "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-asm.c" \
  -o "$TMP/copy.o"
"$CLANG" --target=x86_64-unknown-none-elf -ffreestanding -fno-pic -c \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-copy-asm.S" -o "$TMP/stub.o"
"$NM" "$TMP/stub.o" > "$TMP/symbols"
for symbol in nus_x86_64_copy_bytes_from_user_asm nus_x86_64_copy_bytes_to_user_asm \
  nus_x86_64_copy_from_user_fault_ip nus_x86_64_copy_from_user_fixup_ip \
  nus_x86_64_copy_to_user_fault_ip nus_x86_64_copy_to_user_fixup_ip; do
  grep -q "$symbol" "$TMP/symbols" || { echo "missing symbol: $symbol" >&2; exit 1; }
done
printf '%s\n' 'PHASE785_NATIVE_USER_COPY_ASM_SYMBOLS_OK'
