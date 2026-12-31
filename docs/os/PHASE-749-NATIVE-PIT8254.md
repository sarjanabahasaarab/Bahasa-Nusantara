# Phase 749 — Native PIT 8254

## Implementasi

- Mengonfigurasi channel 0 PIT 8254 pada mode 3 (square-wave generator), binary, low/high byte.
- Menghitung divisor dari clock PIT 1.193182 MHz dengan pembulatan terdekat.
- Menyimpan frekuensi permintaan, frekuensi aktual, dan divisor yang diprogram.
- Seluruh port I/O melewati callback platform sehingga pengujian tidak menjalankan instruksi privileged.
- Menolak frekuensi nol dan menangani batas divisor 1..65535.

## Integrasi dan batasan

- Driver tidak membuka IRQ0 dan tidak mengubah mask PIC.
- Platform wajib menghubungkan callback ke outb nyata, memastikan IDT vector 32/ISR/EOI aktif, lalu mengatur mask IRQ0 secara eksplisit.
- PIT channel 0 hanya menyediakan sumber tick legacy; APIC timer/HPET memerlukan driver terpisah.
- Jika salah satu penulisan port gagal, konfigurasi dianggap gagal dan state software lama dipertahankan; hardware mungkin sudah menerima sebagian byte, sehingga platform harus tetap membiarkan IRQ0 masked.

## Pengujian

Jalankan `sh pengujian/os/uji_native_pit8254_fase749.sh`.
