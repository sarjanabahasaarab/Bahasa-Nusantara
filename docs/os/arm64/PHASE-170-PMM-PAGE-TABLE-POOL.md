# Phase 170 — Integrasi PMM dan Pool Page Table ARM64

## Hasil

Phase 170 menambahkan adapter yang meminta rentang frame fisik kontigu dari PMM,
lalu meminta platform resolver menyediakan alias virtual writable untuk seluruh
rentang tersebut. Alamat fisik tidak pernah di-cast menjadi pointer.

Setelah alias tervalidasi alignment 4 KiB, adapter menginisialisasi pool Phase 169
dan root MMU. Bila resolver atau inisialisasi pool gagal, seluruh frame yang
telah dialokasikan dikembalikan ke PMM. Status rollback dilaporkan terpisah.

## API

- `nusantara_arm64_page_table_pool_pmm_init()`
- Callback resolver menerima konteks, physical base, dan byte length.
- `physical_base_out` hanya diisi setelah pool dan root MMU siap.

## Kontrak platform

Resolver wajib memastikan rentang fisik yang diminta benar-benar memiliki alias
virtual writable, kontigu, dan dapat diakses selama pool hidup. Resolver tidak
boleh mengembalikan pointer ke buffer yang lebih kecil atau alias yang tidak
memetakan rentang fisik tersebut. Pemanggil wajib mempertahankan kepemilikan
frame sampai seluruh translation table dibongkar dan TLB disinkronkan.

## Pengujian

Workflow strict C11 menguji alokasi kontigu setelah frame awal dicadangkan,
inisialisasi root, pengurangan free-frame, kegagalan resolver, rollback seluruh
frame, dan perlindungan frame reserved.

## Batasan

Adapter belum dipanggil dari boot-main. Belum ada resolver produksi/direct map,
belum ada page-table storage identity mapping pada manifest boot, belum ada
TTBR0 install atau aktivasi MMU. Jadi ini integrasi API PMM, bukan bukti bahwa
kernel sudah menjalankan MMU atau menampilkan desktop.
