#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$1"
REVERSE_START="${2:-0}"
BUILD="/tmp/nusantara-phase123-build"
mkdir -p "$BUILD" "$(dirname "$OUT")"
cd "$ROOT"
for source in phase123-qemu address-space mmu mmu-control exception \
              elf64-loader elf64-load process-bootstrap user-syscall percpu \
              user-memory process-scheduler process-syscall-adapter; do
  extra_flags=()
  if [[ "$source" == "phase123-qemu" && "$REVERSE_START" == "1" ]]; then
    extra_flags+=("-DNUSANTARA_PHASE123_REVERSE_START=1")
  fi
  clang --target=aarch64-none-elf -mcpu=cortex-a57 -std=c11 -O2 \
    -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -mgeneral-regs-only \
    -Wall -Wextra -Werror -pedantic -Isrc/runtime/os/arch/arm64 \
    -Isrc/runtime/os/arch/arm64/freestanding -Isrc/runtime/os/scheduler \
    "${extra_flags[@]}" -c "src/runtime/os/arch/arm64/$source.c" -o "$BUILD/$source.o"
done
clang --target=aarch64-none-elf -mcpu=cortex-a57 -std=c11 -O2 \
  -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -mgeneral-regs-only \
  -Wall -Wextra -Werror -pedantic -Isrc/runtime/os/arch/arm64/freestanding \
  -c src/runtime/os/arch/arm64/freestanding/memory.c -o "$BUILD/memory.o"
clang --target=aarch64-none-elf -mcpu=cortex-a57 -ffreestanding -fno-stack-protector \
  -c src/runtime/os/arch/arm64/phase123-entry.S -o "$BUILD/phase123-entry.o"
clang --target=aarch64-none-elf -mcpu=cortex-a57 -ffreestanding -fno-stack-protector \
  -c src/runtime/os/arch/arm64/exception-vectors.S -o "$BUILD/exception-vectors.o"
clang --target=aarch64-none-elf -mcpu=cortex-a57 -std=c11 -O2 \
  -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -mgeneral-regs-only \
  -Wall -Wextra -Werror -pedantic -Isrc/runtime/os/scheduler \
  -c src/runtime/os/scheduler/scheduler.c -o "$BUILD/scheduler.o"
ld.lld -m aarch64elf -nostdlib -T src/runtime/os/arch/arm64/phase117-image.ld \
  -o "$BUILD/nusantara-phase123.elf" \
  "$BUILD/phase123-entry.o" "$BUILD/exception-vectors.o" "$BUILD/phase123-qemu.o" \
  "$BUILD/address-space.o" "$BUILD/mmu.o" "$BUILD/mmu-control.o" "$BUILD/exception.o" \
  "$BUILD/elf64-loader.o" "$BUILD/elf64-load.o" "$BUILD/process-bootstrap.o" \
  "$BUILD/user-syscall.o" "$BUILD/user-memory.o" "$BUILD/process-scheduler.o" \
  "$BUILD/process-syscall-adapter.o" "$BUILD/percpu.o" "$BUILD/scheduler.o" "$BUILD/memory.o"
llvm-readelf -h "$BUILD/nusantara-phase123.elf" | grep -Eq 'Machine:.*AArch64'
llvm-objcopy -O binary "$BUILD/nusantara-phase123.elf" "$OUT"
test -s "$OUT"
echo "Phase 123 two-process QEMU image built (reverse start=$REVERSE_START): $OUT"
