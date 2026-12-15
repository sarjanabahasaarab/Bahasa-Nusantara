# Panduan Uji Komunitas — NUSANTARA OS Phase 50

Dokumen ini membantu kontributor dan penguji mencoba artefak ISO pratinjau NUSANTARA OS yang dihasilkan GitHub Actions.

> **Status:** pratinjau pengembangan. ISO ini membuktikan jalur build dan boot kernel pada QEMU; ini belum merupakan installer produksi atau sistem desktop siap pakai.

## Mengunduh artefak

1. Buka [workflow QEMU x86-64](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042141).
2. Pada bagian **Artifacts**, unduh `nusantara-os-phase50-certified-artifacts`.
3. Ekstrak ZIP. Di dalamnya tersedia `nusantara-os.iso`, kernel ELF, log boot/QEMU, laporan sentinel, validasi ELF, dan `SHA256SUMS`.
4. Artefak GitHub Actions memiliki masa retensi dan dapat kedaluwarsa. Jika sudah tidak tersedia, periksa workflow terbaru yang menghasilkan artefak dengan nama yang sama.

## Memeriksa integritas

Di Linux, macOS, atau Git Bash, jalankan dari direktori hasil ekstraksi:

```sh
sha256sum -c SHA256SUMS
```

Jika `sha256sum` tidak tersedia di macOS, gunakan:

```sh
shasum -a 256 -c SHA256SUMS
```

Jangan lanjutkan pengujian bila checksum tidak cocok.

## Cara mencoba dengan aman

1. Gunakan mesin virtual QEMU atau perangkat uji khusus. Jangan mulai dengan memasang atau menulis ISO ke disk utama komputer.
2. Simpan salinan data penting sebelum eksperimen apa pun.
3. Jalankan ISO sebagai media boot virtual sesuai pengaturan firmware/arsitektur mesin virtual.
4. Catat apakah firmware memuat bootloader, apakah kernel mulai berjalan, dan pesan terakhir yang tampil.
5. Lampirkan log boot atau tangkapan layar yang tidak memuat data pribadi ketika melaporkan hasil.

ISO ini adalah bukti boot kernel x86-64 dalam lingkungan uji yang dinyatakan. Keberhasilan QEMU tidak menjamin kompatibilitas dengan semua PC, laptop, GPU, Wi-Fi, audio, atau perangkat fisik.

## Apa yang sudah diuji oleh CI

Workflow terkait pada saat artefak ini dibuat:

- [QEMU x86-64 dan validasi sentinel](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042141): build ISO dan boot QEMU.
- [Kernel, user mode, dan pipeline ISO](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042229): pengujian Phase 48–50 dan validasi boot.
- [CI lintas platform](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042326): Linux dan Windows lulus pada pemeriksaan terakhir; job macOS masih menunggu runner ketika status terakhir diperiksa.
- [Validasi aplikasi mobile](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042296): Android build dan emulator lulus; iOS Simulator/build telah melewati langkah build dan peluncuran, tetapi pengunggahan bukti masih berjalan ketika status terakhir diperiksa.

Status workflow dapat berubah setelah dokumen ini diperbarui. Selalu periksa hasil terbaru pada tautan Actions di atas.

## Batasan yang diketahui

- Belum ada sertifikasi boot pada beragam perangkat keras fisik.
- Belum ada klaim bahwa installer produksi, desktop lengkap, dukungan driver umum, atau toko aplikasi produksi telah selesai.
- Keberhasilan Android Emulator/iOS Simulator bukan bukti bahwa seluruh sensor dan fitur perangkat fisik sudah tervalidasi.
- Kompatibilitas aplikasi Windows/Linux/Android/macOS masih merupakan sasaran bertahap dan harus dibuktikan per aplikasi.

## Melaporkan hasil

Gunakan [Issue #228 — Community Test](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/228). Sertakan:

- model CPU dan perangkat (hindari nomor seri atau data pribadi);
- hypervisor/versi QEMU dan pengaturan VM;
- hasil checksum;
- langkah yang dilakukan;
- hasil yang diharapkan dan yang benar-benar terjadi;
- log error yang relevan.

Terima kasih sudah membantu menguji NUSANTARA OS. Laporan kegagalan yang dapat direproduksi sangat membantu menentukan prioritas perbaikan berikutnya.
