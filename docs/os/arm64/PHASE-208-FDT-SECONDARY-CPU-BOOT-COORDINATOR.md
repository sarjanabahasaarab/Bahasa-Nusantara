# Phase 208 — FDT-to-secondary CPU boot coordinator

## Tujuan
Menyediakan satu API integrasi yang menyambungkan FDT CPU/PSCI/GIC discovery dengan coordinator peluncuran CPU sekunder yang sudah ada.

## Perubahan
- Menambahkan `secondary-cpu-boot.h/.c`.
- Discovery harus berhasil penuh sebelum resource CPU sekunder disiapkan atau PSCI CPU_ON dipanggil.
- Seluruh buffer, stack, descriptor physical address, callback publikasi cache, dan transport PSCI tetap disediakan platform/pemanggil.
- Hasil memuat discovery status, boot plan, resource prepared count, PSCI accepted count, ONLINE count, serta indeks kegagalan.

## Batasan
- Tidak mengalokasikan stack/per-CPU memory, tidak membuat physical-to-virtual translation, tidak melakukan cache maintenance, dan tidak menginisialisasi GIC lokal.
- API ini belum dipanggil oleh `boot-main.c`; jadi belum mengaktifkan SMP otomatis pada jalur boot produksi.
- ONLINE hanya berarti bootstrap per-CPU telah menerbitkan status ONLINE, bukan GIC atau scheduler siap.
- Kegagalan parsial setelah CPU dilepas firmware tidak dapat di-rollback; storage CPU yang sudah diterima firmware harus tetap hidup.

## Pengujian
Workflow Phase 208 mengompilasi strict C11 dan memeriksa bahwa FDT invalid ditolak sebelum resource preparation/PSCI, serta status hasil diinisialisasi secara deterministik.
