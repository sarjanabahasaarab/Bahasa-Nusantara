# Phase 201 — Integrasi FDT ke rencana CPU sekunder ARM64

## Tujuan
Menghubungkan tiga fondasi yang sudah tersedia: enumerasi topologi CPU dari FDT, penemuan conduit PSCI, dan penyusunan kandidat CPU sekunder Phase 200.

## Implementasi
- API `nusantara_arm64_secondary_cpu_plan_from_fdt()` menjalankan discovery PSCI, enumerasi CPU, lalu planner kandidat secara berurutan.
- Seluruh buffer disediakan pemanggil; tidak ada alokasi dinamis.
- Hasil conduit hanya diterbitkan setelah seluruh proses berhasil.
- Jumlah keluaran selalu nol pada kegagalan; output kandidat dan conduit tidak disentuh jika discovery gagal.
- Kegagalan dibedakan untuk argumen, FDT, conduit PSCI, kapasitas enumerasi, topologi, dan kapasitas rencana.
- Mendukung kueri jumlah kandidat tanpa menulis array keluaran.

## Batasan keselamatan
Phase ini hanya membangun rencana kandidat. Tidak mengalokasikan stack/descriptor, tidak menjalankan PSCI CPU_ON, tidak melakukan cache maintenance, dan tidak mengubah status CPU. Kandidat bukan CPU yang sudah online.

## Validasi
Workflow khusus mengompilasi integrasi dan pengujian host dengan C11 ketat (`-Wall -Wextra -Werror -pedantic`). Pengujian saat ini memeriksa penolakan argumen dan FDT rusak serta memastikan keluaran tidak berubah pada kegagalan. Tes komponen Phase 197, 199, dan 200 tetap menjadi cakupan parser/planner masing-masing.

## Ketergantungan
PR ini ditumpuk di atas Phase 200 (#318) karena tipe kandidat Phase 200 belum menjadi bagian dari `main`. Gabungkan Phase 200 terlebih dahulu sebelum menggabungkan Phase 201.
