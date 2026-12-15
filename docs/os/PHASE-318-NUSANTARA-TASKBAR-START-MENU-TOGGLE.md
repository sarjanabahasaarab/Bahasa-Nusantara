# Fase 318 — Tombol Logo NUSANTARA pada Taskbar

## Implementasi
- Menambahkan hit-test area ikon pertama pada dock/taskbar NUSANTARA.
- Klik pointer-up pada logo membuka Menu Mulai; klik berikutnya menutupnya.
- Perhitungan area logo mengikuti geometri dock yang digunakan scene desktop.
- Callback dipasang melalui input router yang sudah diperkenalkan pada Fase 317.
- Pengujian mengirim event melalui antrean input, bukan memanggil toggle secara langsung.

## Alur
1. Desktop menginisialisasi jembatan peluncur.
2. Desktop memasang jembatan ke input router.
3. Pointer-up di area logo NUSANTARA mengubah status Menu Mulai.
4. Pointer-up pada tile BERKAS meneruskan permintaan ke lifecycle dan mount gate.

## Batasan
- Pengujian ini menggunakan koordinat layar 1024x768 dan model input, bukan perangkat fisik.
- Pengelola Berkas hanya dapat dibuka jika status volume dan seluruh dependensi mount valid.
- Tombol fisik/USB HID dan layar sentuh belum diuji pada perangkat ARM64.
