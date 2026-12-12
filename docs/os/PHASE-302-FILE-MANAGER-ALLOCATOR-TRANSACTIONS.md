# Fase 302 — Transaksi Alokasi Blok Pengelola Berkas

## Perubahan
- Menambahkan lapisan transaksi di atas allocator blok Fase 298 dan jurnal redo Fase 301.
- Alokasi dan pembebasan blok mengubah bitmap RAM, kemudian menyimpan bitmap melalui jurnal write-ahead.
- Snapshot bitmap caller-owned dipakai untuk mengembalikan keadaan RAM bila operasi jurnal melaporkan kegagalan.
- Saat pemulihan, jurnal diputar ulang terlebih dahulu, lalu bitmap persisten dibaca kembali ke allocator.
- Rentang bitmap dan jurnal harus berada di luar satu sama lain dan di dalam kapasitas perangkat.

## API
- nusantara_arm64_fm_allocator_tx_init_v1
- nusantara_arm64_fm_allocator_tx_recover_v1
- nusantara_arm64_fm_block_alloc_tx_v1
- nusantara_arm64_fm_block_free_tx_v1

## Batasan
Ini mengamankan perubahan bitmap allocator, bukan isi data blok atau metadata direktori. Pemanggil wajib menjalankan recovery sebelum menerima operasi baru. Satu transaksi jurnal aktif pada satu waktu; belum ada lock antar-core, sequence superblock, multi-transaction batching, atau driver media nyata. Jika commit gagal setelah record jurnal durable, hasilnya dapat bersifat tidak pasti sampai recovery dijalankan; jangan lanjutkan mutasi sebelum recovery.
