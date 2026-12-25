# Phase 600 — Kontrol mute mikrofon native Linux

## Cakupan
- Menambahkan kunci `mute-mikrofon` bertipe boolean ke kontrak Pengaturan.
- Menampilkan toggle **Bisukan mikrofon** pada panel Preferensi Suara.
- Backend Linux membaca status sumber audio default menggunakan `wpctl get-volume @DEFAULT_AUDIO_SOURCE@`.
- Perubahan memakai `wpctl set-mute @DEFAULT_AUDIO_SOURCE@ 1|0` tanpa shell dan tanpa sudo.
- Setelah perubahan, backend membaca ulang status sumber untuk memastikan hasil.
- Host native C menyediakan pembacaan, deteksi kapabilitas, dan penerapan.
- Adapter renderer, allowlist host, validasi nilai, dan jurnal audit diperbarui.
- Tes backend dan adapter mencakup status awal, mute/unmute, readback, kapabilitas, dan event.

## Batasan dan keamanan
- Fitur hanya mengendalikan sumber audio default PipeWire/WirePlumber.
- Tidak mengklaim pemilihan mikrofon, pengaturan gain, indikator hardware mute, atau kontrol per aplikasi.
- Jika PipeWire/WirePlumber atau default source tidak tersedia, kapabilitas tidak diumumkan dan toggle tetap nonaktif.
- Tidak meminta privilege escalation otomatis.

## Validasi
CI desktop/native dan pengujian pada perangkat Linux dengan mikrofon aktual harus lulus sebelum dianggap siap rilis.
