# Phase 726 — Bounded native ELF64 user-image loader

## Implementasi
- Memvalidasi seluruh tabel program header sebelum address space diubah.
- Membatasi jumlah segmen menjadi 16 dan total memori image menjadi 16 MiB.
- Memeriksa overflow, file range, rentang alamat user, overlap segmen, permission flag, serta entry point pada segmen executable.
- Menolak PT_INTERP, PT_DYNAMIC, dan pemetaan writable+executable.
- Menyediakan backend transaction callbacks: begin, map, copy, zero, commit, abort. Backend wajib menjamin abort mengembalikan address space ke keadaan semula.

## Batas integrasi
Modul ini belum dihubungkan ke kernel boot path, page-table backend, PMM frame allocator, atau IRETQ. Karena itu Phase 726 belum meluncurkan /init. Integrasi berikutnya membutuhkan backend nyata yang mengalokasikan frame, memetakan halaman dengan permission W^X, menyiapkan user stack dan trap frame, lalu menguji transisi Ring 3 pada QEMU.
