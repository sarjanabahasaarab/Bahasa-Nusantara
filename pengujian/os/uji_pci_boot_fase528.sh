#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cd "$ROOT"
bash scripts/build-kernel "$TMP/nusantara-phase528.elf"
test -s "$TMP/nusantara-phase528.elf"
test -s "$TMP/nusantara-phase528.elf.native.json"
grub-file --is-x86-multiboot2 "$TMP/nusantara-phase528.elf"
llvm-readelf -l "$TMP/nusantara-phase528.elf" | grep -q 'LOAD'
node - "$TMP/nusantara-phase528.elf.native.json" "$TMP/nusantara-phase528.elf" <<'NODE'
const fs = require('node:fs');
const m = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
if (m.phase !== 528 || m.architecture !== 'x86_64' || m.format !== 'ELF64') throw new Error('Manifest Phase528 tidak valid');
if (m.nativePayloadIncludedInExecutableLoadSegment !== true) throw new Error('Payload native tidak tercatat masuk PT_LOAD');
if (m.nativePayloadExecutedByBootstrap !== true) throw new Error('Native PCI probe belum ditandai dipanggil bootstrap');
if (m.nativePciProbeExecutedBeforeBootSentinel !== true) throw new Error('Native PCI probe belum dijalankan sebelum sentinel');
if (m.nativeBootstrapPmmProbeExecutedBeforePciEnumeration !== true) throw new Error('Native bootstrap PMM probe belum dijalankan sebelum enumerasi PCI');
if (m.nativeMultiboot2RootPartuuidParserLinked !== true || m.nativeMultiboot2RootPartuuidParserExecutedBeforeBootSentinel !== true) throw new Error('Native root PARTUUID parser belum tertaut dan dijalankan');
if (m.nativeVirtioBlockPciDiscoveryLinked !== true || m.nativeVirtioBlockPciDiscoveryExecutedBeforeBootSentinel !== true) throw new Error('Native VirtIO Block PCI discovery belum tertaut dan dijalankan');
if (m.nativeBootstrapPmmDmaBufferProbeLinked !== true || m.nativeBootstrapPmmDmaBufferProbeExecutedBeforeBootSentinel !== true) throw new Error('Native bootstrap PMM DMA buffer probe belum tertaut dan dijalankan');
if (m.nativeAlignmentPaddingBytes !== ((16 - (m.bootstrapBytes % 16)) % 16)) throw new Error('Padding alignment native tidak sesuai');
if (Number(BigInt(m.nativeEntryPoint) % 16n) !== 0) throw new Error('Entry point native tidak sejajar 16 byte');
if (!Number.isInteger(m.nativePayloadBytes) || m.nativePayloadBytes <= 0) throw new Error('Payload native kosong');
if (!/^[a-f0-9]{64}$/.test(m.nativePayloadSha256)) throw new Error('SHA-256 payload native tidak valid');
const image = fs.readFileSync(process.argv[3]);
const payload = image.subarray(m.nativePayloadFileOffset, m.nativePayloadFileOffset + m.nativePayloadBytes);
if (payload.length !== m.nativePayloadBytes) throw new Error('Payload native terpotong dari ELF');
const digest = require('node:crypto').createHash('sha256').update(payload).digest('hex');
if (digest !== m.nativePayloadSha256) throw new Error('Payload native dalam ELF tidak cocok dengan SHA-256 manifest');
const phoff = Number(image.readBigUInt64LE(32));
const phentsize = image.readUInt16LE(54);
const phnum = image.readUInt16LE(56);
let executableLoad = false;
for (let i = 0; i < phnum; i++) {
  const p = phoff + i * phentsize;
  if (image.readUInt32LE(p) === 1 && (image.readUInt32LE(p + 4) & 1) !== 0) {
    const offset = Number(image.readBigUInt64LE(p + 8));
    const size = Number(image.readBigUInt64LE(p + 32));
    if (m.nativePayloadFileOffset >= offset && m.nativePayloadFileOffset + m.nativePayloadBytes <= offset + size) executableLoad = true;
  }
}
if (!executableLoad) throw new Error('Payload native tidak tercakup dalam segmen PT_LOAD executable');
console.log('[LULUS] Phase 528 native PCI probe tertanam di PT_LOAD ELF64');
NODE
set -x
NUSANTARA_REQUIRE_UEFI=1 bash scripts/make-iso "$TMP/nusantara-phase528.elf" "$TMP/nusantara-phase528.iso"
set +x
test -s "$TMP/nusantara-phase528.iso"
VIRTIO_DISK_IMAGE="$TMP/virtio-blk.img"
truncate -s 64M "$VIRTIO_DISK_IMAGE"
QEMU_EXIT=0
timeout --signal=TERM --kill-after=2s 15s qemu-system-x86_64 \
  -machine pc -cpu qemu64,+nx -m 512M \
  -drive if=none,id=nusantara-root,file="$VIRTIO_DISK_IMAGE",format=raw,cache=none \
  -device virtio-blk-pci,drive=nusantara-root,disable-legacy=on \
  -cdrom "$TMP/nusantara-phase528.iso" -boot d \
  -serial "file:$TMP/phase528-serial.log" -display none \
  -no-reboot -no-shutdown || QEMU_EXIT=$?
if [ "$QEMU_EXIT" -ne 124 ] && [ "$QEMU_EXIT" -ne 0 ]; then
  echo "[GAGAL] QEMU Phase 528 keluar dengan kode $QEMU_EXIT" >&2
  exit 1
fi
echo "=== Log serial QEMU Phase 597/528 ==="
if [ -s "$TMP/phase528-serial.log" ]; then
  cat "$TMP/phase528-serial.log"
else
  echo "[DIAGNOSTIK] Log serial kosong: kernel belum mengirim keluaran COM1."
fi
if ! grep -Fq "NUSANTARA_ROOT_DEVICE_UNSET" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Parser boot tidak mengonfirmasi root selector yang tidak disetel pada ISO live." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_BOOTSTRAP_PMM_RUNTIME_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Probe PMM native belum mengirim sentinel sukses; periksa urutan bootstrap, alamat entrypoint PMM, dan direct-map." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_INITRAMFS_MODULE_RESERVED_AND_VALIDATED" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Modul initramfs belum berhasil dicadangkan dan divalidasi pada jalur boot native." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_INITRAMFS_READONLY_ROOT_MOUNTED entries=0x" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Read-only initramfs root view belum dipasang pada jalur boot native." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_BOOTSTRAP_DMA_BUFFER_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Bootstrap PMM belum menghasilkan DMA buffer kontigu yang valid." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_BOOTSTRAP_DMA_BUFFER_RELEASE_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Bootstrap DMA buffer tidak berhasil dikembalikan ke PMM." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PMM_FREE_COUNT_ALLOC_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Counter frame bebas PMM tidak berkurang satu saat alokasi." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PMM_FREE_COUNT_RESTORED_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Counter frame bebas PMM tidak pulih setelah pelepasan." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PMM_UNALIGNED_FREE_REJECTED_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] PMM menerima pelepasan frame dengan alamat tidak sejajar." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PMM_RESERVED_FREE_REJECTED_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] PMM menerima pelepasan frame yang dicadangkan." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PMM_LIVE_BITMAP_ALLOC_FREE_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Bitmap PMM native tidak membuktikan transisi allocate/free pada QEMU." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_PCI_ENUMERATION_OK count=0x" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Probe PMM lolos, tetapi enumerasi PCI tidak mengirim sentinel sukses." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_VIRTIO_BLK_PCI_DISCOVERY_OK count=0x00000001" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Perangkat modern VirtIO Block QEMU tidak ditemukan oleh discovery PCI read-only." >&2
  exit 1
fi
if ! grep -Fq "NUSANTARA_KERNEL_BOOT_OK" "$TMP/phase528-serial.log"; then
  echo "[GAGAL] Sentinel boot kernel tidak ditemukan." >&2
  exit 1
fi
ROOTFS_LINE="$(grep -n -m1 -F "NUSANTARA_INITRAMFS_READONLY_ROOT_MOUNTED" "$TMP/phase528-serial.log" | cut -d: -f1)"
BOOT_LINE="$(grep -n -m1 -F "NUSANTARA_KERNEL_BOOT_OK" "$TMP/phase528-serial.log" | cut -d: -f1)"
if [ -z "$ROOTFS_LINE" ] || [ -z "$BOOT_LINE" ] || [ "$ROOTFS_LINE" -ge "$BOOT_LINE" ]; then
  echo "[GAGAL] Read-only initramfs root view harus terpasang sebelum sentinel boot kernel." >&2
  exit 1
fi
INITRAMFS_LINE="$(grep -n -m1 -F "NUSANTARA_INITRAMFS_MODULE_RESERVED_AND_VALIDATED" "$TMP/phase528-serial.log" | cut -d: -f1)"
BOOT_LINE="$(grep -n -m1 -F "NUSANTARA_KERNEL_BOOT_OK" "$TMP/phase528-serial.log" | cut -d: -f1)"
if [ -z "$INITRAMFS_LINE" ] || [ -z "$BOOT_LINE" ] || [ "$INITRAMFS_LINE" -ge "$BOOT_LINE" ]; then
  echo "[GAGAL] Validasi initramfs harus terjadi sebelum sentinel boot kernel." >&2
  exit 1
fi
echo "[LULUS] Reservasi initramfs mendahului sentinel boot; probe PMM dan enumerasi PCI terdeteksi pada serial QEMU."
