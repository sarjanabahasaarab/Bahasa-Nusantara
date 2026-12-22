# Fase 519 — Otorisasi Kapabilitas Proses IPC Native v1

## Tujuan
Menerapkan least privilege setelah autentikasi peer. Identitas terautentikasi tidak otomatis memperoleh hak administrator.

## Kebijakan
- Otorisasi membaca konteks proses dari provider kernel/host tepercaya.
- Renderer tidak dapat mengirim atau mengubah principal, PID, generasi proses, kapabilitas, atau status administrator.
- Setiap metode layanan mempunyai kapabilitas eksplisit; metode tak dikenal ditolak (default-deny).
- Mutasi jaringan memerlukan `jaringan.ubah` sekaligus status administrator yang disahkan OS.
- Hak audit keamanan memerlukan `keamanan.audit` dan administrator yang disahkan OS.
- Konteks terikat pada ID sesi, subjek, PID, dan generasi proses untuk menolak PID reuse.
- Provider gagal, konteks malformed, sesi dicabut, atau identitas tidak cocok menghasilkan penolakan.

## Integrasi
Pasang `buatOtorisatorKapabilitasProsesIPCNativeV1(provider).izinkan` sebagai callback `izinkan` dispatcher Fase 515. Provider harus mengambil kapabilitas efektif dari kernel/otoritas OS, bukan dari argumen aplikasi.

## Batas implementasi
Modul ini menyediakan kebijakan dan pengujian kontrak. Provider kernel yang benar-benar mengeluarkan, mencabut, dan menyimpan kapabilitas proses masih harus dihubungkan ke kernel NUSANTARA. Status administrator belum boleh disimpulkan dari nama akun atau konfigurasi renderer.

## Pengujian
`npm run test:native-ipc-process-authorization-v1`
