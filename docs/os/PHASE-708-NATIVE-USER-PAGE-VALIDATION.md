# Fase 708 — Validasi Page Table untuk Memori Pengguna x86_64

## Implementasi
- Walk PML4 address space yang diberikan melalui resolver tabel fisik yang sudah dipakai page-table subsystem.
- Memeriksa PRESENT pada setiap tingkat.
- Menggabungkan hak U/S dan R/W secara efektif dari semua tingkat.
- Memeriksa setiap halaman 4 KiB yang disentuh oleh rentang.
- Mendukung pemetaan huge-page 1 GiB dan 2 MiB untuk validasi akses data.
- Menolak rentang non-user dan overflow.

## Batas integrasi
Caller wajib menahan lifetime/serialisasi address space selama validasi dan copy. Modul ini tidak melakukan pinning, TLB shootdown, copy bytes, atau recovery fault. Callback transfer Fase 707 harus tetap fault-safe; validasi saja tidak menghilangkan race jika pemetaan dapat berubah setelah walk.

## Pengujian
Fixture host membangun tabel 4 tingkat dan memeriksa izin pengguna, izin tulis efektif, halaman tidak hadir, rentang lintas halaman, dan batas user canonical. Ini bukan bukti eksekusi page table hardware atau QEMU.
