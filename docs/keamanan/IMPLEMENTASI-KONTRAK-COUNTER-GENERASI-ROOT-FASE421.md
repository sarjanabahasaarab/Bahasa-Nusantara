# Kontrak API Counter Generasi Root — Fase 421

Status: **abstraksi API dan uji kontrak tersedia; backend hardware belum tersedia**.

## Implementasi

Android host kini memiliki kontrak internal `RootGenerationCounter`:

- `read()` mengembalikan status dan generasi otoritatif.
- `compareAndAdvance(expected, next)` harus melakukan pemeriksaan nilai lama dan kenaikan generasi sebagai satu operasi atomik.
- Nilai generasi negatif atau kenaikan yang tidak benar ditolak.
- Nilai `expected` yang sudah kedaluwarsa menghasilkan `CONFLICT` dan tidak boleh mengubah state.
- Status `UNAVAILABLE` dan `IO_ERROR` adalah kegagalan, bukan nilai generasi nol.

`UnavailableRootGenerationCounter` menjadi implementasi aman sementara. Ia selalu gagal-tertutup dan tidak membuat counter semu pada filesystem aplikasi.

## Kontrak untuk backend produksi

Backend platform hanya boleh dinyatakan memenuhi kontrak jika:

1. State disimpan pada TPM NV, secure element, atau layanan firmware/hardware yang memiliki jaminan monotonic yang terdokumentasi.
2. Baca dan compare-and-advance tahan terhadap replay, snapshot restore, crash, dan akses bersamaan.
3. Operasi atomik menolak nilai harapan yang sudah usang.
4. Kegagalan pembacaan/penulisan tidak menghasilkan nilai default yang dapat dipakai untuk menerima metadata.
5. Identitas perangkat, provisioning, lifecycle, dan jalur pemulihan diaudit.

Penyimpanan biasa di direktori privat Android, SharedPreferences, SQLite, atau file terenkripsi tidak memenuhi syarat anti-rollback hardware.

## Pengujian

Uji JVM mencakup provider tidak tersedia, generasi tidak valid, konflik generasi usang, kenaikan berhasil, dan dua pemanggil bersamaan yang mencoba maju dari generasi sama. Pengujian memakai fake in-memory untuk memeriksa kontrak perangkat lunak; hasilnya **bukan** sertifikasi TPM/secure element.

## Batasan

Fase ini belum menghubungkan API ke alur rotasi root, belum menyediakan backend TPM/secure element Android, belum melakukan provisioning, dan belum mengaktifkan rotasi root produksi. Sampai backend nyata tersedia dan diuji pada perangkat sasaran, keputusan yang memerlukan anti-rollback harus tetap ditolak atau berada dalam mode terbatas.
