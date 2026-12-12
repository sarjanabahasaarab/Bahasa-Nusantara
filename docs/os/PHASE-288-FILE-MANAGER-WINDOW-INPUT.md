# Fase 288 — Integrasi Input dengan Geometri Jendela

## Tujuan
Menghubungkan pemetaan viewport Fase 287 ke adapter input desktop sehingga pointer/touch diarahkan ke koordinat lokal area konten jendela Pengelola Berkas.

## Perubahan
- Mengambil posisi dan ukuran jendela aktif dari window manager.
- Menganggap header/title bar desktop setinggi 32 piksel; area konten dimulai di bawahnya.
- Mengonversi koordinat pointer layar menjadi koordinat lokal konten sebelum dikirim ke event bridge.
- Klik pada title bar, border, atau di luar jendela tidak diteruskan ke Pengelola Berkas.
- Dimensi dialog mengikuti ukuran area konten jendela, bukan ukuran seluruh layar.
- Keyboard tetap diteruskan hanya jika jendela Pengelola Berkas aktif.

## Pengujian
Pengujian integrasi mencakup:
- klik pada title bar diabaikan;
- klik area konten diterima;
- klik yang sama tetap mengenai tile setelah jendela dipindahkan;
- pemetaan tetap benar setelah jendela diubah ukurannya;
- aplikasi lain tidak menerima event Pengelola Berkas.

Workflow menjalankan kompilasi C11 ketat dengan AddressSanitizer dan UndefinedBehaviorSanitizer.

## Batasan
- Tinggi header saat ini ditetapkan 32 piksel sesuai kontrak window manager desktop; jika dekorasi jendela berubah, nilai ini perlu disatukan dengan renderer dekorasi.
- Layout tile Pengelola Berkas masih menggunakan enam posisi demo dan belum dihitung dari daftar VFS dinamis.
- Adapter belum menghubungkan driver perangkat fisik USB/touchscreen/keyboard secara langsung.
- Operasi berkas masih berupa metadata RAM, belum byte berkas persisten pada disk atau penyimpanan Android.
