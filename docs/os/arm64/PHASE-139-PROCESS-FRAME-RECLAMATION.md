# Phase 139 — Process Frame Reclamation

## Tujuan
Menguji bahwa reaper proses melepaskan frame yang benar-benar dialokasikan melalui allocator address-space, bukan hanya membersihkan pointer metadata.

## Cakupan
- 70 siklus proses melalui scheduler ARM64, melebihi kapasitas 64 slot task.
- Membuat address space dan page table melalui allocator halaman tiruan yang melacak setiap frame.
- Memetakan satu frame milik proses (owned) dan satu frame pinjaman (borrowed).
- Menolak reap saat address space masih aktif tanpa melepas frame.
- Menggunakan destructor address-space nyata untuk melepas frame owned dan semua frame page-table.
- Memastikan frame borrowed tidak dilepas oleh address-space destroy, lalu pemilik eksternal melepasnya sendiri.
- Menghitung seluruh alokasi dan pelepasan agar tidak ada kebocoran atau double free pada siklus uji.

## Batasan
Pengujian memakai allocator deterministik di host, bukan allocator fisik perangkat. Ini membuktikan kontrak ownership dan pelepasan frame pada jalur host; bukan validasi SMP, TLB shootdown, DMA, atau hardware nyata.

## Validasi
Workflow `arm64-frame-reclamation-phase139.yml` mengompilasi C11 ketat dan menjalankan 70 siklus.
