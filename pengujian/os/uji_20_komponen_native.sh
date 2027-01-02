#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT"/src/runtime/os/components/*.c \
  "$ROOT/src/runtime/os/network/ipv4.c" \
  "$ROOT/pengujian/os/uji_20_komponen_native.c" \
  -o "$BUILD/uji-20-komponen"
"$BUILD/uji-20-komponen"

"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-partition-block-device.c" \
  "$ROOT/src/runtime/os/components/20-gpt-partition-device.c" \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/pengujian/os/uji_gpt_reader_native.c" \
  -o "$BUILD/uji-gpt-reader"
"$BUILD/uji-gpt-reader"

"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/04-scheduler.c" \
  "$ROOT/pengujian/os/uji_scheduler_lifecycle_native.c" \
  -o "$BUILD/uji-scheduler-lifecycle"
"$BUILD/uji-scheduler-lifecycle"


bash "$ROOT/pengujian/os/uji_hid_key_queue_native.sh"

bash "$ROOT/pengujian/os/uji_ps2_set1_native.sh"


 "$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/14-usb-descriptor.c" \
  "$ROOT/pengujian/os/uji_usb_descriptor_contract.c" \
  -o "$BUILD/uji-usb-descriptor"
"$BUILD/uji-usb-descriptor"


 "$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/19-gpt-partition.c" \
  "$ROOT/pengujian/os/uji_gpt_partition_range_native.c" \
  -o "$BUILD/uji-gpt-partition-range"
"$BUILD/uji-gpt-partition-range"

bash "$ROOT/pengujian/os/uji_gpt_partition_device_fase642.sh"

bash "$ROOT/pengujian/os/uji_virtio_block_device_adapter_fase644.sh"

bash "$ROOT/pengujian/os/uji_fs_mount_v3_partuuid.sh"

bash "$ROOT/pengujian/os/uji_virtio_block_pci_discovery_fase646.sh"

bash "$ROOT/pengujian/os/uji_virtio_block_pci_bind_fase647.sh"

bash "$ROOT/pengujian/os/uji_pmm_dma_buffer_fase648.sh"

bash "$ROOT/pengujian/os/uji_bootstrap_dma_buffer_fase650.sh"

bash "$ROOT/pengujian/os/uji_virtio_block_pci_mmio_owner_fase651.sh"

# Persistent filesystem block allocator lifecycle contract.
bash "$ROOT/pengujian/os/uji_block_bitmap_allocate_release.sh"
