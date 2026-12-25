# Phase 596 — Kontrol mute audio native Linux

## Fitur
- Tambahkan kunci pengaturan boolean `mute` pada kontrak UI dan host.
- Panel Preferensi Suara menampilkan toggle **Bisukan audio** di samping slider volume.
- Backend Linux membaca status mute dari `wpctl get-volume @DEFAULT_AUDIO_SINK@` dan mendeteksi penanda `[MUTED]`.
- Perubahan menggunakan `wpctl set-mute @DEFAULT_AUDIO_SINK@ 1|0`, kemudian membaca ulang status untuk verifikasi.
- Kapabilitas mute hanya aktif bila status perangkat dapat dibaca.
- Operasi masuk daftar izin host dan jurnal audit keamanan.
- Native GTK host menyediakan baca, kapabilitas, dan jalur mutasi mute.
- Regresi backend menguji baca, apply, dan readback.
- Menghapus duplikasi filter katalog Pengaturan yang ditemukan saat audit.

## Batasan
Kontrol ini mengatur sink audio default melalui PipeWire/WirePlumber (wpctl). Pemilihan perangkat output/input, kontrol mikrofon, dan volume per aplikasi belum termasuk dan tetap tidak boleh ditampilkan sebagai sudah berfungsi.

## Validasi
Tes backend memakai runner tiruan untuk memastikan urutan perintah dan readback. CI dan uji pada mesin Linux dengan PipeWire/WirePlumber wajib lulus sebelum dinyatakan siap.
