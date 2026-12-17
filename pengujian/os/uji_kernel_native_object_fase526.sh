#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

CLANG="${CLANG:-clang}"
LLD_LINK="${LLD_LINK:-ld.lld}"
READELF="${READELF:-llvm-readelf}"

COMMON_FLAGS=(
  --target=x86_64-unknown-none-elf
  -std=c11
  -ffreestanding
  -fno-builtin
  -fno-stack-protector
  -fno-pic
  -fno-pie
  -mno-red-zone
  -mcmodel=kernel
  -mno-mmx
  -mno-sse
  -mno-sse2
  -Wall
  -Wextra
  -Werror
  -pedantic
  -Isrc/runtime/os/arch/x86_64
)

"$CLANG" "${COMMON_FLAGS[@]}" -c \
  src/runtime/os/arch/x86_64/pci-config.c \
  -o "$BUILD_DIR/pci-config.o"

"$CLANG" "${COMMON_FLAGS[@]}" -c \
  src/runtime/os/arch/x86_64/kernel-native-contract.c \
  -o "$BUILD_DIR/kernel-native-contract.o"

# Relocatable link proves both freestanding objects can coexist in one native
# x86_64 kernel module unit. This is not the final bootable kernel ELF.
"$LLD_LINK" -r \
  "$BUILD_DIR/pci-config.o" \
  "$BUILD_DIR/kernel-native-contract.o" \
  -o "$BUILD_DIR/nusantara-native-kernel-contract.o"

"$READELF" -h "$BUILD_DIR/nusantara-native-kernel-contract.o" \
  | tee "$BUILD_DIR/elf-header.txt"
grep -Eq 'Class:[[:space:]]+ELF64' "$BUILD_DIR/elf-header.txt"
grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64' "$BUILD_DIR/elf-header.txt"

"$READELF" -s "$BUILD_DIR/nusantara-native-kernel-contract.o" \
  | tee "$BUILD_DIR/symbols.txt"
grep -q 'nusantara_kernel_native_contract' "$BUILD_DIR/symbols.txt"
grep -q 'nus_pci_cf8cfc_read32' "$BUILD_DIR/symbols.txt"

echo "[LULUS] Objek C freestanding x86_64 berhasil dikompilasi dan ditautkan secara relocatable."
echo "[CATATAN] Objek ini belum menjadi entry kernel dan belum menggantikan ELF bootable Phase 520."
