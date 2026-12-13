# Fase 350 — Enkripsi dan Perlindungan Arsip Audit NAS

## Implementasi
- Format amplop `nusantara-nas-audit-encrypted` versi 1 menggunakan AES-256-GCM.
- Setiap arsip menggunakan nonce acak 96-bit dan tag autentikasi 128-bit.
- AAD mengikat ciphertext ke konteks arsip audit NUSANTARA versi 1.
- ID kunci disimpan dalam amplop; kunci 32-byte tidak pernah disimpan dalam file arsip.
- Kunci diambil melalui callback keychain/secret-store milik executable host. Provider menerima ID kunci saat membuka arsip lama agar rotasi kunci dapat didukung.
- Arsip baru ditolak jika key provider tidak tersedia; tidak ada fallback diam-diam ke plaintext.
- Pemulihan, daftar arsip, kuota, retensi, dan ekspor mendekripsi serta memverifikasi arsip sebelum memproses kontennya.
- Ekspor mempertahankan ciphertext terenkripsi; UI membedakan arsip terenkripsi dengan arsip legacy yang masih plaintext.

## Kontrak integrasi host
Executable host wajib menghubungkan `ambilKunciEnkripsiArsipAudit(idKunci?)` ke penyimpanan rahasia OS yang sesuai. Callback tanpa ID harus memberikan kunci aktif untuk enkripsi arsip baru; callback dengan ID harus mengambil kunci yang cocok untuk dekripsi arsip lama. Jangan menggunakan hard-coded key, localStorage, konfigurasi renderer, atau environment variable yang dapat dibaca aplikasi biasa.

## Kompatibilitas dan batasan
- Arsip legacy plaintext masih dapat dibaca dan dipulihkan agar upgrade tidak menghilangkan data lama. Arsip baru tidak akan dibuat tanpa key provider.
- Kunci yang hilang/tidak cocok menyebabkan operasi gagal tertutup; arsip tidak dihapus atau dipulihkan.
- Ketersediaan keychain native belum otomatis aktif hanya karena kontrak host tersedia. Executable desktop harus memasok provider.
- Hash SHA-256 dan AES-GCM mendeteksi kerusakan/perubahan; keduanya tidak melindungi dari administrator/root yang menguasai host dan keychain.
- Enkripsi pada fase ini berlaku untuk arsip audit, bukan jurnal aktif, trust store, atau data aplikasi lain.
