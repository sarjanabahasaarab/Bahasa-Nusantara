#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/native-process-image.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-user-entry.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-process-stack-abi.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-elf64-loader.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-elf64-pmm-backend.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-user-stack.c" \
 "$ROOT/src/runtime/os/arch/x86_64/x86-page-table.c" \
 "$ROOT/src/runtime/os/memory/physical-frame-allocator.c" \
 "$ROOT/src/runtime/os/components/09-initramfs-rofs.c" \
 "$ROOT/src/runtime/os/components/09-initramfs-newc.c" \
 "$ROOT/pengujian/os/uji_native_process_image_fase732.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE732_NATIVE_PROCESS_IMAGE_OK'
