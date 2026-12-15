# Phase 145 — ARM64 PMM/VMM Backend Integration

## Tujuan
Menyediakan adapter nyata antara Physical Frame Allocator (Phase 97) dan Virtual Memory Manager (Phase 98) untuk platform ARM64. Adapter ini menghubungkan alokasi page-table ke frame fisik terkelola dan menyediakan hook pemetaan alias kernel serta invalidasi halaman.

## Implementasi
- `memory-backend.c/.h` mengimplementasikan callback VMM menggunakan PMM.
- Alokasi tabel memakai satu frame PMM dan menolak alamat yang tidak dapat direpresentasikan oleh descriptor VMM.
- Pemetaan tabel didelegasikan ke callback platform `map_frame`, yang wajib menghasilkan alias kernel writable untuk satu frame.
- Pelepasan tabel mengembalikan frame ke PMM.
- Invalidasi virtual address diteruskan ke callback platform jika disediakan.
- Tidak ada heap, asumsi direct map, atau instruksi MMU yang dijalankan adapter.

## Validasi
Workflow khusus mengompilasi PMM, VMM, adapter, dan tes integrasi dengan strict C11. Tes memverifikasi alokasi root/data frame, alokasi tabel perantara melalui PMM, map/lookup dengan offset, unmap, dan pemanggilan hook invalidasi.

## Batasan keselamatan
Adapter ini belum dipanggil oleh entry boot `image.S`. Platform wajib menyediakan peta RAM yang tervalidasi, mencadangkan image kernel/boot data/bitmap, dan menyediakan alias writable untuk page-table frames. Callback invalidasi harus menerapkan barrier dan TLBI sesuai regime aktif; hook ini bukan SMP shootdown. MMU tidak diaktifkan oleh Phase 145 dan tidak ada klaim boot ARM64 produksi atau hardware certification.
