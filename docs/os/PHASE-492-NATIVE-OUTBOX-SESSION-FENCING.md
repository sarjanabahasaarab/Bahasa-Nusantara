# Fase 492 — Fencing Generasi Sesi Native

## Tujuan
Menutup celah time-of-check/time-of-use ketika akun atau sesi berubah setelah aplikasi membaca konteks tetapi sebelum SQLite menyimpan, membaca, atau menghapus outbox.

## Perubahan
- Menambahkan adapter `PenyimpananOutboxNativeDenganFencing`.
- Setiap operasi membawa pengikat sesi berupa `idSesi` dan `generasi`, bukan identitas akun.
- Adapter membaca konteks, memeriksa perubahan generasi, lalu meminta host melakukan operasi dengan pengikat tersebut.
- Host wajib membandingkan pengikat dengan sesi autentikasi tepercaya DI DALAM transaksi/operasi SQLite yang sama dan menolak pengikat usang.

## Batas keamanan
Pengikat sesi bukan token autentikasi dan tidak boleh memberi renderer kuasa memilih principal. Host tetap mengambil principal dari sumber autentikasi native. Pemeriksaan kedua di TypeScript hanya pertahanan tambahan; batas keamanan sebenarnya adalah pemeriksaan atomik di host. Integrasi MainActivity Android dan WebKit Desktop belum diklaim selesai karena shell saat ini belum menyediakan sumber principal autentikasi native yang dapat dipercaya.

## Pengujian
`npm run test:realtime-websocket-outbox-native-fencing-v492` menguji operasi normal, akun berbeda, sesi tidak tersedia, dan pergantian generasi di tengah operasi.
