# Phase 151 — Bounded FDT-to-PMM Bootstrap Orchestration

## Implementasi
Phase 151 menghubungkan parser FDT Phase 147–148, normalisasi memory map Phase 149, dan PMM handoff Phase 150 melalui satu fungsi orkestrasi. Fungsi memvalidasi header FDT, mengekstrak RAM dan /reserved-memory, membaca firmware reserve map, menambahkan reservasi boot dari pemanggil, menormalisasi seluruh rentang, lalu menginisialisasi PMM.

Semua array dan bitmap disediakan pemanggil. Tidak ada heap atau asumsi bahwa alamat virtual bitmap sama dengan alamat fisiknya.

## Kontrak penting
Pemanggil wajib memasukkan rentang kernel, DTB, dan bitmap ke daftar reservasi tambahan. Pemanggil juga wajib memberikan alamat fisik bitmap yang benar dan storage yang cukup. Fungsi menolak input FDT, kapasitas, peta, atau reservasi yang tidak valid.

## Pengujian
Workflow khusus mengompilasi C11 dengan warning sebagai error. Fixture FDT menguji alur parser → normalisasi → PMM, dua reservasi, jumlah frame, serta penolakan free pada frame yang dicadangkan.

## Batasan
Phase 151 belum memanggil fungsi ini dari image.S. Belum ada penentuan ukuran buffer DTB dari protokol boot, pembersihan BSS, penempatan bitmap otomatis, maupun bukti QEMU menjalankan PMM saat boot. Itu tetap menjadi pekerjaan integrasi jalur boot berikutnya. Belum ada sertifikasi perangkat fisik.
