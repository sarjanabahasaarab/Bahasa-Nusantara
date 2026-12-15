# Phase 133 — Scheduler Priority Aging

## Tujuan
Mencegah task berprioritas rendah menunggu tanpa batas ketika task berprioritas lebih tinggi terus aktif.

## Perilaku
- Scheduler memiliki interval aging yang dapat dikonfigurasi; nilai bawaan 10 tick.
- Setiap interval penuh saat task berstatus READY menambahkan satu tingkat pada skor pemilihan efektif task tersebut.
- Skor aging hanya dipakai saat memilih task dan memutuskan preemption. Nilai `base_priority` dan `effective_priority` tidak dimutasi.
- Akumulasi READY tetap memakai penghitung Phase 132 dan direset ketika task benar-benar didispatch.
- Perhitungan skor dijenuhkan pada `UINT64_MAX` agar tidak overflow.

## Priority inheritance dan fairness
Priority inheritance tetap menjadi prioritas dasar efektif: aging ditambahkan di atas `effective_priority`, sehingga owner mutex yang sedang menerima boost tetap dilindungi sampai task READY lain benar-benar melampaui skor tersebut. Task dengan skor sama mengikuti rotasi scheduler yang sudah ada. Aging tidak menggantikan quantum.

## API
`nusantara_os_scheduler_set_aging_interval(scheduler, ticks)` mengatur jumlah tick READY per satu tingkat aging. Nilai nol ditolak.

## Batasan
Ini adalah aging berbasis tick scheduler, bukan waktu kalender. Task yang terus READY akan memperoleh skor lebih tinggi secara bertahap; perilaku real-time dan batas latensi tetap perlu diuji pada beban perangkat keras.

## Validasi
Workflow Phase 133 menjalankan kontrak C11 ketat untuk:
- task rendah akhirnya mem-preempt task tinggi setelah menunggu cukup lama;
- boost priority inheritance tetap dihormati;
- interval nol ditolak;
- aritmetika skor aman saat penghitung menunggu jenuh.
