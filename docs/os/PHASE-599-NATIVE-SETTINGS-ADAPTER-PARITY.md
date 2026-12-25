# Phase 599 — Keselarasan kontrak adapter Pengaturan native

## Temuan audit
Backend Linux dan panel desktop sudah mengenal kunci `mute` dan `kecerahan`, tetapi adapter renderer-to-host pada `adapter-pengaturan-native.ts` masih memakai allowlist dan validator lama. Dampaknya, status kapabilitas kedua fitur dibuang dan respons baca/tulis ditolak sebelum mencapai UI.

## Perbaikan
- Tambahkan `mute` dan `kecerahan` ke allowlist kunci adapter.
- Validasi mute sebagai boolean.
- Validasi kecerahan sebagai angka finite pada rentang 0–100.
- Tambahkan uji kapabilitas, baca, terapkan, batas nilai, dan event subscription untuk kedua kunci.
- Pertahankan penolakan kunci asing dan nilai yang tidak sesuai kontrak.

## Validasi
CI adapter, Pengaturan desktop, TypeScript, host native, dan desktop shell wajib lulus. Tes hardware masih diperlukan untuk memastikan perangkat audio/backlight aktual merespons.
