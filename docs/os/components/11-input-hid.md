# Komponen 11 — Keyboard, mouse dan HID

## Implementasi native yang tersedia

- `11-hid-key.[ch]`: validasi keyboard-page usage non-error `0x04..0xE7` dan bounded ring queue dengan storage caller-owned, tanpa alokasi dinamis.
- `11-ps2-set1.[ch]`: decoder stream scan code PS/2 Set 1 untuk byte make/break, prefix extended `E0`, dan pengenalan/discard urutan Pause `E1`. Decoder menghasilkan scan code mentah beserta flag extended dan pressed; pemetaan ke HID usage atau karakter dilakukan oleh lapisan layout berikutnya.
- Tes mandiri: `uji_hid_key_queue_native.sh` dan `uji_ps2_set1_native.sh`.

Queue tidak menimpa event lama ketika penuh. Pemanggil bertanggung jawab melakukan sinkronisasi lintas CPU/thread; queue belum lock-free atau SMP-safe. Decoder PS/2 hanya memproses byte stream, bukan membaca port I/O, menangani IRQ, atau melakukan polling controller.

## Batas yang belum selesai

Belum ada PS/2 controller initialization/port I/O, IRQ handler, keyboard layout Bahasa Indonesia, key repeat, input routing ke desktop, hotplug, USB HID report descriptor parser, USB host-controller transport, mouse, touchpad, atau Bluetooth HID. Urutan khusus Print Screen belum dinormalisasi dan dapat menghasilkan byte event mentah; lapisan adapter perlu menangani protokol multi-byte tersebut. Decoder tidak boleh dianggap bukti dukungan perangkat fisik.

## Pengujian

Jalankan:
- `bash pengujian/os/uji_hid_key_queue_native.sh`
- `bash pengujian/os/uji_ps2_set1_native.sh`
- `bash pengujian/os/uji_20_komponen_native.sh`

Tes PS/2 memeriksa make/break, extended make/break, prefix pending, Pause sequence, malformed Pause recovery, invalid scan code, dan output unchanged saat tidak ada event.

## Kriteria integrasi berikutnya

1. Tambahkan controller driver dan IRQ-safe byte transport dengan batas timeout.
2. Normalisasikan Print Screen dan protokol multi-byte lain.
3. Petakan scan code ke HID usage lalu layout Bahasa Indonesia.
4. Tambahkan synchronization policy, repeat, input routing, dan lifecycle perangkat.
5. Uji QEMU dan perangkat fisik dengan bukti model serta log.
