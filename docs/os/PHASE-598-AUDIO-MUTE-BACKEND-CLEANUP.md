# Phase 598 — Pembersihan backend audio mute

## Temuan
Audit setelah PR #1322 digabungkan menemukan duplikasi pada backend TypeScript Linux:
- Probe `baca('mute')` dipanggil dua kali saat menghitung kapabilitas.
- Cabang pembacaan mute muncul dua kali; salah satunya memakai pola regex yang salah escape sehingga tidak mendeteksi penanda `[MUTED]` dari wpctl.
- Cabang penerapan mute muncul dua kali.

## Perbaikan
- Sisakan satu probe kapabilitas mute.
- Sisakan satu parser status mute yang mengenali `[MUTED]` dan nilai volume valid.
- Sisakan satu cabang mutasi `wpctl set-mute`.
- Perluas tes transisi mute dari aktif ke nonaktif dan sebaliknya, termasuk readback.

## Dampak
Tidak mengubah API publik atau perilaku UI. Memperbaiki konsistensi pembacaan status dan menghindari panggilan backend berulang yang tidak perlu.

## Validasi
Workflow backend Linux, host native, desktop shell, dan pemeriksaan statis harus lulus sebelum merge. Pengujian perangkat fisik PipeWire/WirePlumber tetap diperlukan.
