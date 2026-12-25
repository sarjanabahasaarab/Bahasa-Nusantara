# Komponen 11 — Keyboard, mouse dan HID

## Implementasi native yang tersedia

File `src/runtime/os/components/11-hid-key.[ch]` menyediakan:
- validasi event keyboard HID dengan usage key non-error `0x04..0xE7`, termasuk modifier usages `0xE0..0xE7);
- bounded ring queue menggunakan storage yang disediakan pemanggil, tanpa alokasi dinamis;
- operasi `nus_hid_key_queue_init`, `nus_hid_key_queue_push`, `nus_hid_key_queue_pop`, dan `nus_hid_key_queue_count`;
- status terpisah untuk invalid input/descriptor, queue kosong, dan queue penuh.

Queue tidak menimpa event lama ketika penuh. Pemanggil bertanggung jawab melakukan sinkronisasi jika producer dan consumer berjalan pada CPU/thread berbeda; implementasi ini belum lock-free atau SMP-safe.

## Batas yang belum selesai

Ini bukan driver HID lengkap. Belum ada USB HID report descriptor parser, USB host-controller transport, PS/2 scan-code decoder, keyboard layout Bahasa Indonesia, key repeat, input routing ke desktop, hotplug, mouse, touchpad, atau Bluetooth HID. Usage range validation juga tidak menggantikan validasi report descriptor dari perangkat.

## Pengujian

Jalankan `bash pengujian/os/uji_hid_key_queue_native.sh`. Test memeriksa usage valid/invalid, modifier usage, empty/full, wraparound, FIFO ordering, dan invalid arguments dengan C11 serta warnings-as-errors.

## Kriteria integrasi berikutnya

1. Hubungkan USB HID report parser dengan event normalisasi yang sama.
2. Tambahkan decoder PS/2 dan adapter perangkat.
3. Tambahkan synchronization policy yang sesuai dengan interrupt context dan SMP.
4. Tambahkan input routing, keyboard layout, repeat, dan hotplug lifecycle.
5. Uji perangkat virtual QEMU dan perangkat fisik; jangan mengklaim dukungan hardware tanpa bukti.

## Bukti perubahan

Implementasi queue dan pengujian kontrak berada pada PR #1276. CI khusus harus lulus sebelum perubahan digabung.
