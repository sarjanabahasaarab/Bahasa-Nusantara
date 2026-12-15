# Panduan Uji Publik NUSANTARA OS — Phase 50

Dokumen ini membantu kontributor dan pengguna awal mencoba ISO pratinjau NUSANTARA OS x86-64 dengan aman serta melaporkan hasilnya.

> **Status:** pratinjau eksperimental untuk pengujian. ISO Phase 50 berhasil dibangun dan diuji boot melalui QEMU pada CI, tetapi belum merupakan sistem operasi desktop siap pakai atau installer produksi.

## 1. Unduh artefak ISO

1. Buka [GitHub Actions — QEMU x86-64 Bare-Metal Boot & Sentinel Verification](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/46533042141).
2. Masuk ke bagian **Artifacts** pada halaman run.
3. Unduh artefak bernama `nusantara-os-phase50-certified-artifacts`.
4. Ekstrak ZIP. Berkas utama yang diuji adalah `nusantara-os.iso` (salinan `nusantara-phase50.iso juga disertakan).

Artefak Actions memiliki masa retensi dan dapat kedaluwarsa. Jika sudah tidak tersedia, periksa run CI terbaru atau minta artefak baru melalui issue pengujian.

## 2. Verifikasi integritas

Di Linux atau macOS, jalankan dari direktori hasil ekstraksi:

```sh
sha256sum nusantara-os.iso
```

Hash SHA-256 yang diharapkan:

```
3dac1c08f6443c7d53cba4adb4d25b776cf190937a4cb78f17d7e67f1a4a939b
```

Di Windows PowerShell:

```powershell
Get-FileHash .\nusantara-os.iso -Algorithm SHA256
```

Pastikan nilai hash cocok sebelum menjalankan ISO.

## 3. Jalankan dengan mesin virtual

**Utamakan mesin virtual. Jangan memasang atau menguji ISO ini pada disk utama komputer.**

Contoh konfigurasi awal:
- Arsitektur: x86-64.
- CPU: 2 inti.
- RAM: 2 GB atau lebih.
- Media boot: berkas `nusantara-os.iso`.
- Disk virtual: opsional; jangan gunakan disk fisik atau partisi berisi data penting.

Gunakan QEMU, VirtualBox, atau perangkat virtualisasi lain yang mendukung boot ISO. Pilih firmware/boot mode yang sesuai dengan konfigurasi ISO dan mesin virtual. Simpan log atau tangkapan layar jika terjadi kegagalan.

Contoh menjalankan QEMU:

```sh
qemu-system-x86_64 \
  -m 2048 \
  -smp 2 \
  -cdrom nusantara-os.iso \
  -boot d
```

Perintah ini hanya contoh untuk mesin Linux yang sudah memasang QEMU; opsi perangkat dapat perlu disesuaikan dengan lingkungan masing-masing.

## 4. Laporkan hasil

Laporkan temuan di [Issue #228 — Community Test Phase 50](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/228). Sertakan:
- Hasil: berhasil boot / gagal boot / berhenti pada tahap tertentu.
- CPU dan arsitektur host.
- Sistem operasi host dan hypervisor/versinya.
- Mode firmware/boot yang digunakan.
- Pesan error atau log relevan.
- Langkah yang dapat mengulang masalah.

Jangan sertakan kata sandi, kunci privat, atau data pribadi dalam log.

## 5. Cakupan dan batasan pengujian

CI Phase 50 memvalidasi build kernel dan ELF, pembuatan ISO, boot QEMU headless, serta 19 sentinel. Ini merupakan bukti pengujian pada lingkungan CI tertentu, bukan jaminan kompatibilitas dengan seluruh perangkat keras.

Hal-hal yang belum boleh diasumsikan:
- kompatibilitas dengan semua PC, laptop, GPU, Wi-Fi, audio, atau perangkat periferal;
- tersedianya desktop grafis dan aplikasi harian lengkap;
- dukungan instalasi permanen yang aman;
- kesiapan produksi atau penggunaan untuk data penting.

NUSANTARA OS masih dalam pengembangan aktif. Kontribusi laporan uji membantu memetakan masalah kompatibilitas sebelum cakupan perangkat diperluas.
