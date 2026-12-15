# Integrasi Native Push Android — Phase 39

## Bridge Android

`NativePushJavascriptBridge` menyediakan dua operasi JavaScript melalui objek `NusantaraPushBridge`:

- `daftarkan(callbackId)`: meminta token asli dari Firebase Cloud Messaging.
- `hapusPendaftaran(callbackId)`: meminta FCM mencabut token perangkat.

Hasil dikirim kembali melalui `window.__nusantaraNativePushResult(callbackId, hasil)`. ID callback dibatasi ke karakter alfanumerik, garis bawah, dan tanda hubung. Operasi bersamaan ditolak. Token tidak pernah dibuat secara lokal dan tidak ditulis ke log.

## Konfigurasi deployment wajib

Host aplikasi harus memasang konfigurasi Firebase Android yang cocok dengan application ID, biasanya melalui `google-services.json` dan plugin Google Services sesuai proyek Firebase deployment. Berkas konfigurasi tidak disertakan di repositori dan tidak boleh diganti dengan kredensial contoh.

Jika Firebase belum diinisialisasi, bridge mengembalikan `FIREBASE_BELUM_DIKONFIGURASI` dan tidak mengaku berhasil. Setelah konfigurasi tersedia, build Android dan pengujian perangkat harus dijalankan dengan proyek Firebase nyata untuk memverifikasi penerbitan dan pencabutan token.

## Batasan saat ini

Bridge Android ini merupakan lapisan native FCM; adapter TypeScript lintas platform belum otomatis memanggil callback bridge tersebut. Integrasi adapter-runtime, pengujian instrumentasi Android, konfigurasi Firebase deployment, dan implementasi APNs iOS masih diperlukan sebelum Phase 39 dapat dinyatakan selesai.
