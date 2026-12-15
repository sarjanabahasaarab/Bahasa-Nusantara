# Phase 20 — Integrasi Pengelola Memori

Menyediakan fasad sistem memori terpadu yang mengorkestrasi komponen yang sudah dibangun pada Phase 5 dan Phase 12–19.

## Komponen terhubung
- Physical memory allocator (Phase 5) melalui Memory Guard (Phase 17).
- Process manager (Phase 12) dan isolasi ruang alamat (Phase 13).
- Virtual Memory Manager dan model page table empat tingkat (Phase 14).
- Demand paging dan penanganan page fault (Phase 15).
- Kernel Heap Manager (Phase 18).
- Kernel Slab Allocator (Phase 19).

## API utama
- `alokasikan`: memilih backend slab atau heap.
- `aksesAlokasi` / `lepaskanAlokasi`: akses dengan handle terpadu.
- `daftarkanWilayah` / `aksesVirtual` / `lepaskanWilayah`: mengelola wilayah virtual dengan demand paging.
- `verifikasi`: menjalankan verifikasi semua tujuh subsistem dan relasi handle/wilayah.
- `statistik`, `inspeksiAlokasi`, `inspeksiWilayah`, dan `ambilAudit`.

## Uji
```sh
node --test os-mandiri/fase-20-integrasi-pengelola-memori/test/memory-system.test.js
node os-mandiri/fase-20-integrasi-pengelola-memori/src/utama.js
```

## Batas implementasi
Fase ini menyatukan API dan pemeriksaan konsistensi, bukan mengubah model sebelumnya menjadi kernel native. Pool memori proses, pool isolasi virtual, dan pool heap kernel dikonfigurasi terpisah. Page table, alamat, handle, canary, dan akses masih metadata JavaScript; belum ada pointer native, byte RAM aktual, MMU/TLB CPU, atau exception page-fault hardware. Belum ada SMP locking, per-CPU cache, DMA/IOMMU, swap, atau copy-on-write.
