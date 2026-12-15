# Fase 353 — Adapter Windows Credential Manager untuk Arsip Audit NAS

## Tujuan

Menyediakan adapter host untuk mengambil dan memprovisikan kunci enkripsi arsip audit NAS melalui Windows Credential Manager (Generic Credentials), dengan kontrak yang kompatibel dengan provider kunci Fase 351.

## Implementasi

- Target kredensial berada di bawah `NusantaraOS/NASAudit/`.
- Penunjuk kunci aktif disimpan pada target `active`; kunci berdasarkan ID disimpan pada `key/<id>`.
- Hanya kredensial bertipe Generic yang diterima.
- ID dibatasi ke karakter alfanumerik, titik, garis bawah, dan tanda hubung.
- Blob dibatasi maksimum 2.560 byte; material AES-256 harus tepat 32 byte.
- Adapter menyediakan operasi lookup serta fungsi provisioning host/admin.
- Salinan sementara dibersihkan setelah digunakan.
- Provider dapat diinjeksi ke `DependensiHostPaketNAS` melalui helper fase ini.

## Kontrak native wajib

Executable host harus menyediakan binding tepercaya yang memanggil Win32 `CredReadW` dan `CredWriteW` untuk `CRED_TYPE_GENERIC`. Binding pembacaan wajib menyalin `CredentialBlob` sebelum memanggil `CredFree`, memvalidasi ukuran, dan tidak mencatat isi blob. Penulisan harus meneruskan blob langsung ke API native tanpa renderer, berkas sementara, argumen proses, atau log.

Modul TypeScript ini **belum** memanggil Win32 secara langsung dan tidak mengklaim keychain Windows aktif. Tanpa binding native yang diinjeksi executable host, integrasi belum tersedia. Uji otomatis menggunakan binding tiruan hanya untuk memeriksa kontrak adapter, bukan membuktikan operasi OS nyata.

## Provisioning dan rotasi

Provisioning harus dijalankan oleh proses host/admin tepercaya. Simpan kunci baru terlebih dahulu, kemudian perbarui penunjuk aktif. Pertahankan kunci lama selama masih ada arsip yang menggunakannya. Jangan menaruh kunci di renderer, localStorage, variabel lingkungan, argumen command line, atau log.

## Persistensi

Default adapter meminta persistensi `local-machine`; host dapat memilih `enterprise` atau `session` sesuai kebijakan keamanan perangkat. Keputusan aktual mengikuti implementasi native dan konteks akun Windows yang menjalankan host.

## Pengujian

Jalankan:

```sh
npm run test:desktop-nas-audit-credential-manager-windows-v353
```

Pengujian memeriksa guard platform, pointer aktif, lookup kunci, ID invalid, kunci hilang, ukuran blob, tipe kredensial, dan provisioning.

## Batasan

- Belum ada binding Win32 native dalam executable host.
- Belum ada dialog UI untuk membuka/mengelola Windows Credential Manager.
- Belum ada uji integrasi pada Windows nyata; CI Linux hanya menguji kontrak dengan binding tiruan.
- Fitur enkripsi arsip harus tetap dinyatakan tidak aktif sampai host memasang binding native dan lulus uji baca/tulis keyring pada Windows.
