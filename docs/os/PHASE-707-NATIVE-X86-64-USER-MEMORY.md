# Fase 707 — Copyin/Copyout Memori Pengguna x86_64

## Implementasi
- Menyediakan API native `copy_from_user` dan `copy_to_user`.
- Memeriksa rentang alamat lower-half, overflow, pointer nol, dan batas salinan 1 MiB.
- Meminta backend memvalidasi seluruh rentang dengan hak READ atau WRITE sebelum transfer.
- Backend transfer wajib menggunakan akses kernel yang fault-safe dan tidak boleh mengembalikan sukses untuk transfer parsial.

## Kontrak integrasi kernel
Callback `validate` harus berjalan pada address space proses pemanggil dan memeriksa setiap halaman serta izin U/S dan R/W yang efektif. Callback transfer harus menangani fault dengan mekanisme exception-table/fixup atau mekanisme fault-safe setara. Kernel wajib menahan kunci/lifetime address space dari validasi sampai transfer agar pemetaan tidak berubah di antaranya. API ini tidak mengimplementasikan page-table walk, pinning, atau fault recovery sendiri.

## Pengujian dan batas
Fixture host memeriksa salinan, penolakan izin, kegagalan transfer, pointer nol, batas canonical user range, dan batas ukuran. Ini menguji kontrak wrapper; bukan bukti akses page table hardware, isolasi proses nyata, atau boot QEMU.
