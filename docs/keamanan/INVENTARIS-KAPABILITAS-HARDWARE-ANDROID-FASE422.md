# Inventaris Kapabilitas Keamanan Perangkat Keras Android — Fase 422

Status: **deteksi fitur StrongBox informasional; counter monotonik belum tersedia**.

## Perubahan

Host Android memeriksa fitur sistem `android.hardware.strongbox_keystore` pada API 28 ke atas. Pada API lebih rendah, konteks tidak tersedia, atau pemeriksaan gagal, hasilnya menyatakan fitur tidak tersedia/tidak dapat diperiksa.

Laporan memisahkan tiga hal:

- `strongBoxFeatureAdvertised`: perangkat mengiklankan fitur StrongBox KeyStore.
- `monotonicCounterAvailable`: selalu `false` pada implementasi ini.
- `antiRollbackReady`: selalu `false` pada implementasi ini.

## Mengapa StrongBox tidak sama dengan counter

StrongBox adalah lingkungan aman untuk operasi dan penyimpanan kunci. Keberadaan fitur tersebut tidak dengan sendirinya menyediakan API counter generasi root yang dapat dibaca dan dinaikkan secara atomik. Karena itu, hasil deteksi tidak boleh dipakai untuk mengaktifkan rotasi root atau menerima metadata lama/baru berdasarkan asumsi anti-rollback.

## Perilaku aman

- Pemeriksaan gagal atau fitur tidak diiklankan: tidak ada klaim kemampuan.
- StrongBox diiklankan: hanya dicatat sebagai kapabilitas KeyStore.
- Counter monotonik dan kesiapan anti-rollback tetap tidak tersedia.
- Implementasi `UnavailableRootGenerationCounter` tetap menjadi backend default.

## Pengujian

Uji JVM memastikan kedua kondisi (StrongBox diiklankan/tidak diiklankan) selalu melaporkan counter dan kesiapan anti-rollback sebagai tidak tersedia. Ini bukan pengujian perangkat fisik dan bukan sertifikasi keamanan perangkat.
