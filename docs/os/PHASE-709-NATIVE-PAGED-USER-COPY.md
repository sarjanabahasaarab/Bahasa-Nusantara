# Fase 709 — Integrasi Copyin/Copyout dengan Page Table Native

## Implementasi
- Menggabungkan validasi PML4 Fase 708 dengan transfer Fase 707.
- Mengunci lifetime/mutasi address space sebelum validasi dan menahan guard hingga transfer selesai.
- Copy-out memerlukan hak tulis efektif pada seluruh tingkat page table.
- Copy-in memerlukan pemetaan hadir dan U/S efektif.
- Callback transfer wajib fault-safe dan melaporkan transfer parsial sebagai gagal.
- Semua jalur setelah guard berhasil diambil melepaskan guard.

## Integrasi platform
Platform menyediakan page-table resolver, root PML4 proses aktif, physical-address width, guard address-space, serta copy primitive fault-safe. Guard harus mencegah unmap/remap dan penghancuran root selama operasi. Callback transfer harus mengakses alamat user dengan mekanisme kernel yang dapat pulih dari page fault; fungsi ini tidak menggantikan exception-table/fixup.

## Batas validasi
Fixture host menguji urutan lock/validate/copy/unlock, izin tulis, kegagalan lock, dan kegagalan transfer. Ini belum membuktikan copy primitive perangkat keras, syscall dispatcher produksi, atau QEMU Ring 3.
