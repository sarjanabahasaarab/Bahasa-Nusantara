# Fase 354 — Adapter macOS Keychain untuk Arsip Audit NAS

## Tujuan

Menyediakan adapter host untuk menyimpan dan mengambil kunci enkripsi arsip audit NAS melalui macOS Keychain, mengikuti kontrak bersama Fase 351.

## Implementasi

- Menggunakan service tetap `com.nusantara.os.nas-audit`.
- Menyimpan penunjuk kunci aktif pada account `active`.
- Menyimpan kunci per ID pada account `key/<id>`.
- Hanya menerima item kelas Generic Password.
- Memvalidasi ID dan ukuran data; kunci AES-256 harus tepat 32 byte.
- Menyediakan provisioning yang hanya boleh dipanggil host/admin tepercaya.
- Menghapus salinan buffer sementara setelah digunakan.
- Menyediakan pilihan akses `when-unlocked-this-device-only` (default) atau `after-first-unlock-this-device-only`.
- Provider dapat diinjeksi ke `DependensiHostPaketNAS`.

## Kontrak native wajib

Executable host harus menyediakan binding Security.framework yang mengimplementasikan pencarian item melalui `SecItemCopyMatching`, penambahan/pembaruan melalui `SecItemAdd`/`SecItemUpdate`, dan pelepasan seluruh objek Core Foundation dengan benar. Binding harus menyalin data `CFData` ke buffer yang dimiliki host sebelum melepas objek native, memvalidasi kelas item, serta tidak pernah mencatat isi rahasia.

Modul TypeScript ini **belum** memanggil Security.framework secara langsung dan tidak mengklaim Keychain aktif. Tanpa binding native yang diinjeksi executable host, integrasi belum tersedia. Pengujian memakai binding tiruan untuk memeriksa kontrak, bukan membuktikan operasi Keychain pada macOS sungguhan.

## Provisioning dan rotasi

Provisioning harus dilakukan oleh executable host atau alat admin tepercaya. Simpan kunci baru dahulu, kemudian ubah penunjuk aktif. Pertahankan kunci lama sampai tidak ada arsip yang memerlukannya. Jangan mengirim rahasia melalui renderer, localStorage, berkas sementara, argumen proses, atau log.

## Kebijakan akses

Default `when-unlocked-this-device-only` membatasi akses ketika perangkat terkunci dan mencegah migrasi item ke perangkat lain melalui backup. Pilihan `after-first-unlock-this-device-only` dapat dipakai host yang memerlukan akses setelah boot pertama, dengan pertimbangan keamanan yang sesuai. Keputusan akhir tetap bergantung pada atribut Keychain yang benar-benar diterapkan binding native.

## Pengujian

Jalankan:

```sh
npm run test:desktop-nas-audit-keychain-macos-v354
```

Pengujian memeriksa guard platform, pointer aktif, lookup ID, ID invalid, kunci hilang, ukuran data, kelas item, provisioning, dan pilihan akses.

## Batasan

- Binding Security.framework native belum disediakan executable host.
- Belum ada dialog izin atau pengelolaan Keychain di antarmuka Pengaturan.
- CI Linux hanya menguji kontrak dengan binding tiruan; belum ada uji integrasi pada macOS nyata.
- Enkripsi arsip tidak boleh dinyatakan aktif di macOS sampai host menginjeksi binding native dan lulus uji baca/tulis Keychain pada perangkat macOS.
