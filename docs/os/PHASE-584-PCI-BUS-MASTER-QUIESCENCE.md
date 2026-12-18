# Phase 584 — PCI Bus Master disable terverifikasi

## Tujuan
Menyediakan operasi PCI config-space untuk menonaktifkan bit Bus Master Enable pada register Command dan memverifikasi hasil readback.

## Implementasi
- Menggunakan callback I/O 16-bit agar pengujian host tidak menjalankan instruksi privileged.
- Memakai lock transport CF8/CFC yang sama dengan operasi PCI lainnya.
- Mempertahankan bit Command lain, termasuk Memory Space Enable dan I/O Space Enable.
- Menolak BDF yang tidak valid sebelum akses perangkat.
- Memeriksa bahwa bit Bus Master benar-benar bernilai nol setelah penulisan.

## Batasan penting
Mematikan Bus Master adalah satu langkah awal penghentian DMA, bukan bukti lengkap bahwa semua transaksi DMA yang sudah berjalan telah selesai atau bahwa perangkat berhenti. Pemanggil tetap harus memastikan mekanisme reset perangkat, readback/status yang sesuai, sinkronisasi interrupt, dan quiescence bus sesuai spesifikasi perangkat/platform. Jangan menandai recovery guard quiesced hanya karena fungsi ini sukses.

## Pengujian
Workflow mengompilasi strict C11 dan menjalankan mock config-space untuk memeriksa read-modify-write, readback, preservasi bit lain, idempotensi, dan penolakan BDF invalid. Tidak menjalankan port I/O nyata atau QEMU.
