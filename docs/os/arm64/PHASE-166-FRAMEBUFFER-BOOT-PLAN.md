# Phase 166 — Rencana Aktivasi Framebuffer pada Boot ARM64

## Tujuan
Menyatukan handoff framebuffer FDT (Phase 163), layout alamat virtual tervalidasi (Phase 164), dan allocator jendela framebuffer (Phase 160/165) menjadi satu pemeriksaan kesiapan sebelum pemetaan.

## Perubahan
- Status membedakan framebuffer tidak tersedia dari descriptor/handoff yang rusak.
- Descriptor divalidasi ulang dan rentang fisiknya harus cocok persis dengan handoff.
- Klasifikasi RAM-backed atau Device-MMIO dipertahankan dalam rencana.
- Jendela VA diambil hanya dari layout tervalidasi dan harus cukup untuk seluruh rentang framebuffer.
- Allocator VA diikat ke layout hanya setelah seluruh pemeriksaan handoff dan ukuran lolos.

## Batasan keselamatan
Modul ini hanya menyiapkan rencana dan allocator VA. Ia tidak mengambil lease, memasang PTE, mengaktifkan MMU, mengubah TTBR0, menginisialisasi driver display, atau menampilkan piksel. Aktivasi nyata tetap menunggu konfigurasi produksi untuk root page table, alokasi tabel, pemetaan identitas kode/stack/DTB/UART, dan alamat linker yang terbukti tidak tumpang tindih.

## Pengujian
Workflow Phase 166 mengompilasi kontrak C11 dengan opsi -Wall -Wextra -Werror -pedantic, mencakup keadaan absent, handoff valid, mismatch reservasi, serta jendela virtual yang terlalu kecil.
