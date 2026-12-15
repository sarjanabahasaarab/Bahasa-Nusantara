# Phase 177 — Kontrak PSCI CPU_ON ARM64

## Tujuan
Menyediakan fondasi standar untuk meminta firmware/platform menyalakan CPU sekunder pada sistem ARM64 melalui PSCI 0.2 atau lebih baru.

## Implementasi
- Function ID 64-bit PSCI `CPU_ON`: `0xC4000003`.
- Mendukung conduit HVC dan SMC yang dipilih oleh konfigurasi platform.
- Urutan argumen diverifikasi: target MPIDR, alamat entry sekunder, dan context ID.
- Menolak conduit tidak dikenal, MPIDR sentinel invalid, entry kosong/tidak sejajar 4-byte, transport kosong, dan output kosong sebelum memanggil firmware.
- Mengembalikan nilai PSCI mentah tanpa mengubah kode error firmware seperti `ALREADY_ON`.
- Menyediakan seam transport untuk pengujian host tanpa menjalankan instruksi HVC/SMC.
- Pada host non-AArch64, wrapper native secara eksplisit melaporkan bahwa operasi tidak didukung.

## Kontrak penggunaan
1. Platform harus menentukan conduit PSCI dari firmware/device tree/ACPI; jangan menebak HVC atau SMC.
2. Caller menyiapkan stack dan state per-CPU sebelum meminta CPU sekunder aktif.
3. Entry sekunder harus berupa trampoline AArch64 yang aman dan dapat menerima context ID.
4. Hasil PSCI `SUCCESS` hanya berarti permintaan diterima; CPU tetap harus melewati bootstrap sekunder, memasang TPIDR_EL1, menyiapkan router lokal, lalu mempublikasikan status online dengan sinkronisasi yang benar.

## Pengujian
Host test memeriksa function ID, conduit, urutan argumen, preservasi hasil PSCI, dan penolakan input invalid tanpa memanggil transport.

## Batasan
Phase ini belum melakukan discovery PSCI, belum menentukan conduit platform, belum mengaktifkan CPU sekunder saat boot, belum menambahkan assembly trampoline/stack switching, dan belum membuktikan SMP pada QEMU atau perangkat fisik. Phase 178–179 akan menangani bootstrap sekunder, GIC/IPI, sinkronisasi online, dan bukti multi-core.
