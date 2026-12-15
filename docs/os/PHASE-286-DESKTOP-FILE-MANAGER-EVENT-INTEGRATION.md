# Fase 286 — Integrasi Event Desktop dan Pengelola Berkas

## Perubahan
- Menambahkan adapter antara antrean input desktop ARM64 Fase 247 dan jembatan event Pengelola Berkas Fase 285.
- Setiap event ternormalisasi dimasukkan ke antrean router desktop dan diproses oleh pengelola jendela.
- Event pointer kiri dan keyboard diteruskan ke Pengelola Berkas hanya jika jendela aplikasi aktif memiliki identitas `NUSANTARA_ARM64_APP_FILES`.
- Mendukung HID keyboard untuk huruf, angka, tanda baca dasar, spasi, Backspace, Enter, Escape, dan Shift.
- Event pada aplikasi lain tidak dikirim ke controller Pengelola Berkas.
- Menambahkan tes integrasi serta workflow CI.

## Kontrak pemanggilan
Loop desktop memanggil `nusantara_arm64_desktop_file_manager_route_event_v1` untuk event ternormalisasi yang diterima. Fungsi memproses satu event melalui router desktop; bila jendela aktif adalah File Manager, event yang relevan diteruskan ke bridge Fase 285.

## Batasan
- Adapter ini adalah integrasi sisi aplikasi dengan router desktop yang sudah ada, bukan driver HID/interrupt atau loop scheduler kernel.
- Koordinat masih mengikuti koordinat layar yang digunakan kontrak input File Manager; konversi posisi jendela dan clipping area konten perlu diselesaikan pada tahap berikutnya.
- Layout hit-test File Manager masih memiliki geometri demo terbatas.
- Dialog input masih ASCII; IME/Unicode belum tersedia.
- Operasi file masih metadata RAM, belum I/O penyimpanan fisik.
