# Komponen 14 — USB dan periferal

## Status implementasi yang terverifikasi

- `14-usb-descriptor.[ch]` menyediakan pembacaan satu descriptor generik, validasi batas rantai descriptor, dan validasi panjang untuk descriptor standar Device, Configuration, String, Interface, serta Endpoint.
- Pembaca satu descriptor menolak pointer NULL, buffer kurang dari dua byte, panjang descriptor di bawah dua byte, dan panjang yang melebihi buffer tersedia.
- Validator rantai menolak header/descriptor terpotong dan hanya memperbarui jumlah descriptor setelah seluruh rantai valid.
- Validator standar memeriksa konsistensi pointer, panjang, dan tipe descriptor; String harus memiliki panjang genap untuk unit UTF-16LE.
- Tes host mandiri: `pengujian/os/uji_usb_descriptor_contract.c`; terintegrasi ke `pengujian/os/uji_20_komponen_native.sh`.

## Batas dukungan

Ini **belum merupakan USB host stack atau driver USB**. Belum ada enumerasi perangkat, kontrol transfer, endpoint scheduler, xHCI/EHCI/OHCI controller, DMA mapping, interrupt completion, timeout/recovery, hotplug, USB Mass Storage, atau USB HID transport. Validator standar baru mencakup lima tipe descriptor inti; descriptor class/vendor-specific dan tipe standar lain belum divalidasi. Parser belum memeriksa seluruh field semantik, rentang nilai, total length konfigurasi, atau konsistensi antar-descriptor. Jangan menyatakan dukungan perangkat USB fisik berdasarkan parser ini saja.

## Pengujian

Jalankan:
- `cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 src/runtime/os/components/14-usb-descriptor.c pengujian/os/uji_usb_descriptor_contract.c -o /tmp/uji-usb-descriptor && /tmp/uji-usb-descriptor`
- `bash pengujian/os/uji_20_komponen_native.sh`

Tes mencakup descriptor inti yang valid, tipe/length tidak cocok, String berpanjang ganjil, tipe tidak didukung, pointer NULL, output tidak berubah saat gagal, panjang terlalu kecil/terlalu besar, rantai multi-descriptor, buffer kosong, dan header/descriptor terpotong.

## Langkah integrasi berikutnya

1. Lengkapi validasi field semantik dan relasi antar-descriptor, termasuk total length dan jumlah interface.
2. Definisikan kontrak transfer control dan status completion/timeout sebelum menghubungkan controller.
3. Implementasikan controller transport per arsitektur dengan DMA dan IRQ yang aman.
4. Tambahkan enumerasi, teardown/hotplug, serta kelas HID dan Mass Storage.
5. Uji QEMU dan perangkat fisik; catat controller, device ID, log, dan keterbatasan.

## Bukti perubahan

Tes descriptor generik ditambahkan pada PR yang memperbarui dokumen ini. Hasil CI harus diperiksa sebelum menyatakan kontrak lulus.
