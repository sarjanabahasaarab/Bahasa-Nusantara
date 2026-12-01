# Phase 162 — Pelepasan Pemetaan Framebuffer ARM64 yang Aman

## Perubahan
- MMU dapat melepas rentang PTE yang telah diverifikasi terhadap alamat fisik dan AttrIdx yang diharapkan.
- Operasi melakukan preflight seluruh halaman sebelum perubahan PTE, lalu membersihkan leaf PTE.
- Pada AArch64, perubahan diikuti DSB, TLBI VMALLE1IS, DSB, dan ISB.
- Tabel perantara tidak dibebaskan; ini mencegah pelepasan tabel yang mungkin masih dipakai pemetaan lain.
- Helper framebuffer menghitung alamat fisik awal halaman dari alamat piksel yang mungkin memiliki offset.
- Integrasi window melakukan unmap terlebih dahulu dan baru melepaskan lease VA setelah unmap berhasil.
- Kegagalan unmap mempertahankan lease. Hasil mapping parsial wajib melalui pemulihan page table oleh pemilik address-space sebelum lease dilepas.

## Kontrak keselamatan
Pemanggil wajib menserialisasi perubahan page table dan operasi allocator window. Preflight mengurangi risiko perubahan parsial; pemanggil tetap harus mencegah pemetaan bersamaan pada rentang yang sama. TLBI yang digunakan adalah invalidasi global EL1 yang konservatif, bukan invalidasi per-VA. Tabel perantara sengaja tidak direklamasi.

API pelepasan setelah rebuild adalah API attestasi: hanya boleh dipanggil setelah pemilik address-space membangun ulang/membersihkan seluruh page table terkait dan menyelesaikan invalidasi TLB yang diperlukan. API ini tidak melakukan rebuild sendiri.

## Batasan
Belum dihubungkan ke boot-main atau driver display. Belum ada bukti gambar tampil pada perangkat fisik. Implementasi ini tidak menangani koherensi DMA atau sinkronisasi perangkat display.
