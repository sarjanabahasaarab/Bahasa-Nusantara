# Phase 143 — Kernel Address-Space Provenance

## Tujuan
Menghilangkan kemungkinan scheduler menetapkan sembarang alamat fisik yang sejajar halaman sebagai root kernel. Phase 142 sudah mengunci nilai root setelah ditetapkan, tetapi belum membuktikan bahwa root tersebut milik address space kernel yang dikelola manager.

## Perubahan
- Tambahkan penanda peran `kernel_space` pada objek address space.
- Tambahkan `nusantara_arm64_address_space_create_kernel`; hanya satu objek kernel yang dapat dibuat per manager.
- `nusantara_arm64_address_space_set_kernel_root` kini menerima root hanya jika cocok dengan objek kernel yang terdaftar dan terinisialisasi.
- Address space kernel tidak dapat dihancurkan melalui jalur penghancuran address space proses.
- Jalur QEMU dua proses menggunakan API pembuatan kernel khusus.
- Kontrak Phase 120 menguji penolakan root proses, root tak terdaftar, dan penghancuran objek kernel.

## Batasan
API ini menetapkan provenance melalui objek kernel yang dibuat oleh jalur inisialisasi kernel. Integrasi boot awal tetap harus memastikan hanya kode boot tepercaya yang memanggil `create_kernel`. Ini bukan bukti firmware/DTB tervalidasi, bukan perlindungan terhadap kernel yang sudah kompromi, dan belum menambahkan SMP/TLB shootdown atau ASID.