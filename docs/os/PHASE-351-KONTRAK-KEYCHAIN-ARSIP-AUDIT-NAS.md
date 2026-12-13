# Fase 351 — Kontrak Keychain NUSANTARA OS

## Tujuan
Menyediakan batas integrasi resmi antara host paket NAS dan penyimpanan rahasia native OS untuk kunci enkripsi arsip audit Fase 350.

## Implementasi
- `PenyimpananRahasiaOS` mewajibkan operasi mengambil kunci aktif dan mengambil kunci berdasarkan ID.
- `buatPenyediaKunciArsipAuditOS` memvalidasi ID, ukuran material AES-256 tepat 32 byte, dan kecocokan ID saat membaca arsip lama.
- Material kunci disalin ke buffer baru agar buffer internal secret-store tidak terekspos langsung ke pemanggil.
- Kunci lama yang hilang, keychain terkunci, respons rusak, atau ID tidak cocok selalu gagal tertutup.
- Tidak ada fallback ke file biasa, environment variable, localStorage, atau kunci bawaan.

## Kewajiban executable host
Executable desktop harus menghubungkan antarmuka ini ke layanan native yang sesuai:
- macOS: Keychain Services.
- Linux: Secret Service API / keyring desktop yang tersedia.
- Windows: Windows Credential Manager / DPAPI-backed secret storage.

Modul ini **belum** mengimplementasikan pemanggilan native ke tiga layanan tersebut. Status integrasi harus tetap tidak tersedia sampai executable memasok adapter OS sungguhan. Kunci lama harus dipertahankan berdasarkan ID selama arsip terkait masih disimpan; penghapusan kunci harus didahului kebijakan migrasi/retensi yang aman.

## Verifikasi
Uji kontrak mencakup kunci aktif, lookup kunci lama, ID tidak valid/tidak cocok, kunci hilang, panjang kunci salah, adapter tidak lengkap, dan kegagalan keychain.
