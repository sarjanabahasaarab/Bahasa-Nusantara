# Fase 356 — Integrasi Provider Kunci ke Host NAS

## Implementasi
- Host NAS menerima konfigurasi provider keychain lintas platform dari executable host tepercaya.
- Provider yang dipilih dipakai langsung untuk mengenkripsi arsip audit baru dan membuka arsip lama berdasarkan ID kunci di envelope.
- Status host melaporkan kesiapan keychain dan kemampuan enkripsi arsip secara eksplisit.
- Salinan kunci dihapus dari buffer host setelah operasi kriptografi selesai.
- Kontrak callback lama tetap didukung untuk migrasi host; jika provider baru dikonfigurasi, provider tersebut menjadi sumber utama.
- Tidak ada fallback plaintext ketika keychain tidak tersedia. Rotasi/pembuatan arsip terenkripsi tetap gagal tertutup.

## Pengujian
Uji integrasi menggunakan adapter Credential Manager tiruan untuk memastikan provider platform terhubung ke host, status kesiapan benar, arsip audit dienkripsi, dan host tanpa binding tidak melaporkan enkripsi aktif.

Jalankan npm run test:desktop-nas-audit-host-key-provider-v356.

## Batasan
Binding native Windows Credential Manager dan macOS Keychain masih harus disediakan executable host. Linux memerlukan Secret Service aktif. Pengujian ini belum menggantikan verifikasi native pada perangkat nyata.
