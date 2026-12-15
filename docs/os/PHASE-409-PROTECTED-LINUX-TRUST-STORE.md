# Fase 409 — Pemeriksaan trust store Linux terlindungi

## Implementasi
- Host memeriksa direktori tetap `/etc/nusantara/trust.d` melalui `open(O_DIRECTORY | O_NOFOLLOW)`.
- Direktori wajib berupa direktori milik root dan tidak writable oleh group/others.
- Setiap berkas `.pub` diperiksa dengan `openat(..., O_NOFOLLOW)`; symlink, berkas non-reguler, kepemilikan bukan root, izin tulis group/others, dan ukuran selain 32 byte ditolak.
- Format yang disiapkan adalah kunci publik Ed25519 mentah sepanjang 32 byte.
- Direktori kosong atau satu saja kunci yang tidak aman membuat pemeriksaan gagal.
- API host menyediakan `nusantaraNative.keamanan.periksaTrustStore()`.

## Batas keamanan
Fase ini hanya mengaudit struktur dan izin trust store. Belum memverifikasi tanda tangan Ed25519, belum menetapkan proses provisioning/rotasi/revokasi kunci, dan belum membuktikan bahwa renderer tidak dapat memalsukan pemanggilan bridge. Tidak ada kunci bawaan atau kunci otomatis dipercaya. Instalasi dan penghapusan paket tetap terkunci.
