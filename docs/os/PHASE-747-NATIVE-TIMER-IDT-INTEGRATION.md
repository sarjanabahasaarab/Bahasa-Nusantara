# Phase 747 — Integrasi timer IRQ0 dengan IDT native

## Perubahan

- Menambahkan konfigurator gate IRQ0 pada IDT native yang sudah ada.
- Memasang handler di vector 32 sebagai interrupt gate Ring 0 (DPL 0), selector kernel code, IST 0.
- Menolak konfigurasi jika IDT belum diinisialisasi, callback LIDT tidak tersedia, atau IDT sudah dipasang.
- Menambahkan pengujian encoding descriptor dan larangan mutasi setelah instalasi.

## Batas tanggung jawab

Fase ini hanya membentuk descriptor IDT. Fungsi tidak menjalankan LIDT, tidak mengubah PIC/APIC, tidak memprogram PIT, dan tidak membuka mask IRQ0. Platform wajib memastikan alamat handler valid serta terpetakan sebagai kernel text, TSS/stack dan seluruh jalur exception sudah siap sebelum memasang IDT.

## Validasi

Jalankan:

```sh
sh pengujian/os/uji_native_timer_idt_fase747.sh
```

Tes memeriksa field descriptor vector 32, selector, DPL, IST, alamat handler, pemanggilan callback instalasi IDT, dan penolakan konfigurasi ulang setelah IDT aktif. Tes ini bukan bukti interrupt hardware/QEMU.
