# Fase 365 — Verifikasi Integritas Cadangan Kunci NAS

## Tujuan
Status cadangan kunci arsip audit NAS tidak cukup hanya menampilkan waktu, ID kunci, dan ukuran. Host kini mengikat metadata cadangan ke sidik SHA-256 dari bundle yang disimpan, lalu meminta pemeriksaan native terhadap berkas aktual saat status dibaca.

## Perubahan
- Metadata pencadangan mencakup SHA-256 bundle, dihitung di proses host.
- Kontrak native verifikasiCadanganKunciNative mengembalikan salah satu status: terverifikasi, hilang, berubah, atau tidak_dapat_diperiksa.
- Status yang diterima Settings menampilkan hasil integritas dengan label bahasa Indonesia.
- Metadata lama yang tidak memiliki hash diperlakukan sebagai tidak_dapat_diperiksa, bukan dianggap valid.
- Perbaikan pemeriksaan tipe pada uji Fase 364: nilai dari callback async disimpan melalui objek pemegang agar TypeScript tidak menyimpulkannya sebagai never.

## Batas keamanan dan integrasi
Executable host wajib menyimpan metadata secara atomik di penyimpanan privat dan menghitung ulang SHA-256 dari berkas cadangan yang benar-benar dibaca melalui mekanisme filesystem native yang aman. Callback verifikasi tidak boleh mempercayai hash yang dikirim renderer atau sekadar mengembalikan status tetap. Jalur filesystem tetap berada di host dan tidak dikirim ke renderer.
Pengujian fase ini memakai binding native tiruan untuk menguji kontrak dan alur status. Ini belum menjadi sertifikasi filesystem nyata pada Linux, Windows, atau macOS. Sampai executable host mengimplementasikan callback tersebut, UI dengan benar menampilkan bahwa integritas belum dapat diperiksa.

## Pengujian
- SHA-256 metadata cocok dengan bundle yang disimpan.
- Status berkas cocok, berubah, hilang, dan tidak dapat diperiksa.
- Metadata lama tanpa SHA-256 tidak dianggap terverifikasi.
- Regresi lint Fase 364 diperbaiki.