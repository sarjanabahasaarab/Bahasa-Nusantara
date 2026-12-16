# Fase 15 — Page Fault Handler dan Demand Paging

Fase ini menambahkan model penanganan page fault di atas VMM Fase 14 dan isolasi Fase 13.

## Kemampuan
- Mendaftarkan wilayah virtual yang belum mengalokasikan halaman fisik.
- Memuat satu halaman 4 KiB ketika alamat pertama kali diakses.
- Memeriksa izin baca/tulis/eksekusi dan perlindungan wilayah kernel.
- Membedakan halaman belum hadir, pelanggaran izin, alamat tidak valid, proses nonaktif, dan kegagalan pemetaan.
- Mempertahankan isolasi berdasarkan PID dan melepaskan halaman ketika wilayah dibuang.
- Statistik dan verifikasi konsistensi halaman yang dimuat.

## Menjalankan
```sh
node os-mandiri/fase-15-page-fault-demand-paging/src/utama.js
node --test os-mandiri/fase-15-page-fault-demand-paging/test/page-fault.test.js
```

## Batas implementasi
Ini adalah simulasi perangkat lunak. Belum ada exception vector, ISR, CR2, pemulihan register, atau page-fault handler yang dipasang ke CPU. Halaman tidak benar-benar di-zero-fill atau diambil dari disk. Belum ada swap, file-backed mapping, copy-on-write, page replacement, atau aktivasi MMU/TLB hardware.
