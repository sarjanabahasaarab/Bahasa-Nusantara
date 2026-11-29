# Phase 142 — Kernel Root Identity Validation

## Perubahan
Process scheduler kini memeriksa daftar address space yang dikelola manager ketika diinisialisasi. Jika `kernel_root_physical` sama dengan root milik address space pengguna yang terdaftar dan terinisialisasi, inisialisasi ditolak dengan `NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_ARGUMENT`.

## Alasan
Phase 141 mencegah fungsi deactivation memasang root user yang dikelola manager sebagai root kernel. Phase 142 menutup kesalahan konfigurasi lebih awal: scheduler tidak boleh menerima root tersebut sebagai fallback kernel, karena exit proses terakhir bergantung pada root ini untuk meninggalkan address space proses sebelum reclamation.

## Pengujian
Kontrak Phase 120 diperluas:
- Root user yang terdaftar ditolak sebagai root kernel.
- Objek scheduler tetap tidak terinisialisasi setelah penolakan.
- Root kernel eksternal yang valid tetap diterima.
- Siklus dua proses, pergantian address space, yield, exit, dan reap tetap diuji oleh kontrak yang sama.

Workflow khusus Phase 120 otomatis dijalankan ulang untuk perubahan ini.

## Batasan
Validasi memastikan root kernel bukan root user yang saat itu terdaftar. Ia belum membuktikan bahwa root eksternal tersebut benar-benar root kernel yang dipasang firmware/bootloader; sumber kebenaran konfigurasi boot dan SMP/TLB shootdown masih pekerjaan lanjutan.
