# Phase 748 — Native PIC 8259

## Implementasi

- Remap master/slave PIC ke vector 0x20–0x2f menggunakan ICW1–ICW4.
- Menutupi seluruh IRQ sebelum konfigurasi dan membiarkannya tetap tertutup setelah init.
- Menyediakan mask/unmask per IRQ; membuka cascade IRQ2 otomatis saat IRQ slave dibuka.
- Mengirim EOI ke slave sebelum master untuk IRQ 8–15.
- Semua operasi port I/O melewati callback platform agar dapat diuji tanpa instruksi privileged.

## Kontrak keselamatan

- Platform wajib menghubungkan callback ke instruksi inb/outb nyata dan hanya memanggil dari konteks kernel x86 yang sesuai.
- IRQ0 tetap masked sampai IDT, ISR, timer bridge, PIT, TSS, dan jalur exception siap.
- Driver ini hanya untuk legacy 8259 PIC; sistem APIC/IOAPIC harus memakai driver/routing terpisah.
- Kegagalan remap berusaha menutup kedua PIC. Tidak ada klaim hardware interrupt/QEMU dari pengujian hosted.

## Pengujian

`sh pengujian/os/uji_native_pic8259_fase748.sh`
