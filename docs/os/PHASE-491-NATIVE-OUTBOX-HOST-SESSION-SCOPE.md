# Fase 491 — Ruang Sesi Outbox Native yang Dikuasai Host

## Tujuan
Mengurangi kepercayaan terhadap identitas akun yang dikirim renderer ke jembatan native. Operasi native tidak lagi menerima `identitasPengguna` sebagai argumen simpan, daftar, atau hapus.

## Kontrak
- Host menyediakan konteks sesi aktif melalui sumber autentikasi native yang tepercaya.
- Host menyediakan operasi `simpanDalamSesiAktif`, `daftarDalamSesiAktif`, dan `hapusDalamSesiAktif` tanpa argumen identitas pengguna.
- Host wajib menentukan principal dan ruang penyimpanan dari sesi native yang sedang aktif pada setiap operasi; pemeriksaan harus tetap benar saat logout atau pergantian akun bersamaan.
- Adapter TypeScript memeriksa kesesuaian konteks untuk menolak operasi lintas akun di sisi aplikasi.
- Identitas tidak disalin ke payload perintah native. Saat daftar, adapter mengikat hasil ke identitas dari konteks host yang dibaca.

## Pengujian
`pengujian/realtime/uji_outbox_native_session_fase491.ts` memeriksa penyimpanan, daftar, penghapusan, pergantian akun, sesi tidak tersedia, dan memastikan identitas tidak dikirim pada payload simpan.

## Batasan penting
Ini adalah kontrak dan adapter sisi aplikasi, bukan integrasi native yang telah selesai. Android `MainActivity` dan host WebKit Desktop tetap harus mengimplementasikan API host tersebut dengan mengambil principal dari autentikasi yang mereka percayai, lalu mengikat principal itu ke transaksi SQLite. Jangan meneruskan `user_id` dari renderer sebagai bukti autentikasi. Belum ada sertifikasi emulator/perangkat, dan tidak diklaim exactly-once global.
