# Phase 576 — VirtIO Block FLUSH

## Tujuan
Menyediakan permintaan FLUSH untuk perangkat VirtIO Block agar lapisan penyimpanan dapat meminta perangkat menyelesaikan penulisan yang tertunda sebelum verifikasi metadata GPT.

## Implementasi
- Menambahkan tipe permintaan `VIRTIO_BLK_T_FLUSH` (nilai 4).
- Menyiapkan rantai dua deskriptor: header permintaan dan status perangkat.
- Menolak permintaan bila pemanggil belum menyatakan fitur `VIRTIO_BLK_F_FLUSH` berhasil dinegosiasikan.
- Menambahkan jalur submit DMA yang memeriksa identitas pemetaan queue, buffer header/status, sinkronisasi DMA, publikasi queue, dan notifikasi.
- Memperbaiki validasi completion agar status DMA dibaca dari segmen yang benar untuk permintaan FLUSH.
- Memperbaiki hasil executor GPT agar jumlah write yang dicoba juga tersedia pada hasil sukses.

## Batasan
- Nilai `flush_feature_negotiated` harus berasal dari hasil negosiasi fitur perangkat yang sebenarnya; nilai itu bukan bukti negosiasi telah dilakukan.
- Belum ada lifecycle driver lengkap untuk reset, negosiasi fitur, alokasi DMA, discovery PCI/BAR, atau polling completion pada perangkat nyata.
- Uji fase ini memvalidasi pembentukan permintaan FLUSH di host, bukan persistensi disk QEMU/fisik.
- ISO belum dinyatakan siap instalasi.


## Isolasi DMA
Submission READ/WRITE dan FLUSH menolak buffer queue, header, data, dan status yang memiliki rentang fisik atau virtual saling tumpang tindih. Kontrak ini mencegah descriptor ring ditimpa oleh payload atau status request. Pemeriksaan rentang memakai aritmetika overflow-safe pada kontrak DMA bersama Phase 531.
