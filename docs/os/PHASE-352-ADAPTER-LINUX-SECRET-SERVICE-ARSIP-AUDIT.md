# Fase 352 — Adapter Linux Secret Service untuk kunci arsip audit NAS

## Ringkasan
Adapter `buatPenyimpananRahasiaLinuxSecretService` menghubungkan kontrak Fase 351 ke Secret Service Linux melalui program `secret-tool` dari libsecret.

## Prasyarat dan provisioning
- Sistem harus menyediakan sesi pengguna grafis/D-Bus Secret Service dan executable `secret-tool`.
- Host harus memprovisikan dua item rahasia ke keyring pengguna sebelum fitur enkripsi arsip diaktifkan:
  - item penunjuk aktif: atribut `application=nusantara-os`, `purpose=nas-audit-active`, nilai rahasia berupa ID kunci aktif.
  - item kunci: atribut `application=nusantara-os`, `purpose=nas-audit-key`, `key-id=<ID>`, nilai rahasia berupa Base64 dari tepat 32 byte acak.
- Contoh provisioning dilakukan oleh administrator melalui `secret-tool store`; nilai kunci dikirim melalui stdin oleh alat provisioning tepercaya, bukan ditulis pada argumen proses, shell history, konfigurasi, atau log.
- Rotasi: simpan item kunci baru, ubah penunjuk aktif ke ID baru, dan pertahankan kunci lama selama arsip dengan ID tersebut masih disimpan. Jangan hapus kunci lama sebelum seluruh arsip terkait kedaluwarsa atau dimigrasikan.

## Keamanan
- Menjalankan executable dengan `spawnSync`, daftar argumen terpisah, `shell:false`, batas waktu dan batas output.
- Rahasia hanya lewat stdout dari lookup dan tidak menjadi argumen proses.
- Tidak ada pembuatan kunci otomatis atau fallback ke berkas/environment/localStorage.
- ID, Base64 kanonis, dan panjang 32 byte diverifikasi; kegagalan keyring, timeout, item hilang, atau data rusak gagal tertutup.
- Pesan error tidak meneruskan stderr yang mungkin berisi detail sensitif.

## Batasan
Adapter ini membaca keyring Secret Service yang sudah diprovisikan; belum menyediakan UI provisioning, dialog unlock native, atau daemon keyring tanpa sesi pengguna. Beberapa lingkungan Linux server/headless tidak menyediakan Secret Service. Di lingkungan itu, fitur enkripsi tetap tidak tersedia. Integrasi executable host harus memasok adapter ini hanya pada Linux dan tidak boleh menampilkan status aktif sebelum uji runtime nyata berhasil.

## Pengujian
Pengujian mencakup pembacaan penunjuk aktif dan kunci, lookup ID lama/hilang, validasi ID/Base64/panjang kunci, executable tidak tersedia, timeout, platform salah, serta penolakan path executable yang tidak valid.
