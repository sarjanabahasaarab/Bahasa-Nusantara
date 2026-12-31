# Phase 729 — Backend pemetaan ELF64 user berbasis PMM

## Cakupan
Adapter transaksi antara loader ELF64 bounded, allocator frame fisik platform, direct-map resolver, dan API page-table user x86-64.

## Perilaku
- Satu frame fisik per halaman virtual PT_LOAD.
- Mapping USER dengan proteksi writable/executable dari ELF; W+X tetap ditolak loader.
- Frame dibersihkan sebelum dipakai; file bytes dan zero-fill ditulis melalui resolver frame.
- Metadata kepemilikan dipertahankan untuk rollback.
- Commit mempertahankan mapping dan ownership dalam metadata backend; fungsi destroy menyediakan unmap/free retry-safe setelah process lifetime berakhir.\n- Penyalinan file ELF dilakukan melalui physical alias sehingga segmen RX yang sudah dipetakan read-only tetap dapat diisi sebelum Ring3 dijalankan.

## Batas keselamatan
- Caller wajib menyediakan page-table mutation guard/TLB semantics yang sesuai dan serialisasi PMM.
- Kapasitas metadata harus cukup; loader membatasi image 16 MiB dan backend menyediakan maksimum 4096 halaman.
- Jika unmap atau free gagal, abort mempertahankan metadata yang tersisa agar cleanup dapat dicoba kembali.
- Belum terhubung ke scheduler, process object, user stack, syscall frame, atau boot path /init. Tidak membuktikan Ring3 launch.

## Integrasi
Backend ini belum ditambahkan ke kernel build sampai pengujian transaksi dan rollback diverifikasi.
