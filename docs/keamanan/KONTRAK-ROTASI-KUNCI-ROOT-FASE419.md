# Kontrak Rotasi Kunci Root Trust Store — Fase 419

Status: rancangan kontrak keamanan; **belum mengaktifkan rotasi produksi**.

## Tujuan

Menentukan protokol yang dapat diaudit untuk mengganti trust anchor `root-metadata.pub` tanpa menerima metadata lama, menerima kunci yang dicabut, atau kehilangan kemampuan pemulihan. Implementasi produksi hanya boleh dilakukan setelah tersedia penyimpanan state monotonic yang berada di luar kendali proses pengguna dan prosedur provisioning root yang dapat diverifikasi.

## Model kepercayaan

- **Root aktif**: kunci Ed25519 yang saat ini tertanam/provisioned sebagai trust anchor.
- **Root penerus**: kunci baru yang hanya boleh menjadi aktif setelah transisi disahkan root aktif.
- **Metadata transisi**: objek bertanda tangan yang mengikat identitas root lama, root baru, nomor generasi, waktu berlaku, dan hash metadata.
- **State monotonic**: nomor generasi tertinggi yang telah diterima, disimpan pada TPM NV, secure element, atau layanan perangkat keras/firmware yang menyediakan monotonic counter. File biasa di filesystem tidak memenuhi syarat.
- **Recovery authority**: kunci pemulihan offline yang disimpan terpisah dan memerlukan kebijakan multi-pihak; bukan fallback otomatis ketika verifikasi gagal.

## Format konseptual transisi

Metadata transisi kanonis memuat sekurang-kurangnya:
- `format = NUSANTARA-ROOT-ROTATION-V1`
- `rootLamaId` dan fingerprint SHA-256 root lama
- `rootBaruId` dan kunci publik Ed25519 baru (32 byte)
- `generasiLama` dan `generasiBaru`, dengan generasi baru tepat lebih besar
- `berlakuMulaiUnix` dan `berlakuSampaiUnix`
- `hashMetadataSebelumnya` untuk rantai transisi
- tanda tangan root lama atas byte kanonis metadata
- tanda tangan root baru atas byte kanonis metadata sebagai bukti kepemilikan kunci

Kedua tanda tangan harus valid. Parser harus menolak field wajib yang hilang, tipe data salah, ID tidak valid, duplikasi field kritis, representasi non-kanonis, generasi overflow, dan masa berlaku yang tidak masuk akal. Tanda tangan dihitung atas byte kanonis yang persis sama; jangan parse lalu serialisasi ulang untuk menentukan byte yang ditandatangani.

## Prosedur transisi

1. Verifikasi metadata dengan root yang saat ini dipercaya.
2. Pastikan fingerprint root lama cocok dengan trust anchor aktif.
3. Verifikasi tanda tangan root lama dan proof-of-possession root baru.
4. Pastikan generasi baru lebih besar dari generasi monotonic perangkat.
5. Periksa masa berlaku menggunakan sumber waktu tepercaya; bila waktu tidak dapat dipercaya, hentikan operasi yang memerlukan rotasi.
6. Tulis kandidat root baru ke area staging yang terlindungi, lalu baca ulang dan verifikasi.
7. Perbarui monotonic counter melalui API platform tepercaya. Jika API tidak tersedia/gagal, jangan aktifkan root baru.
8. Jadikan root baru aktif secara atomik hanya setelah counter berhasil maju. Setelah counter maju, kegagalan aktivasi harus masuk mode pemulihan, bukan kembali menerima generasi lama.
9. Catat fingerprint, generasi, hasil, dan alasan keputusan pada audit log yang terlindungi.

## Anti-rollback dan pemulihan

- State generasi pada filesystem saja **tidak** melindungi dari rollback karena penyerang dapat memulihkan snapshot lama.
- Boot dengan generasi metadata di bawah counter perangkat harus ditolak.
- Bila counter perangkat tidak tersedia, rusak, atau tidak dapat dibaca, sistem masuk mode terbatas dan tidak memasang paket/metadata baru.
- Recovery hanya boleh menggunakan recovery authority yang disahkan melalui prosedur offline multi-pihak dan harus menghasilkan generasi lebih tinggi daripada counter yang sudah tercatat.
- Tidak boleh ada tombol “abaikan verifikasi”, fallback ke root lama, atau pengaktifan otomatis berdasarkan file cadangan.
- Pemulihan tidak boleh menurunkan counter atau menerima metadata dengan generasi yang sama tetapi konten berbeda.

## State machine

`TRUSTED_CURRENT -> TRANSITION_VERIFIED -> STAGED -> COUNTER_ADVANCED -> ROOT_ACTIVATED`

Kegagalan sebelum `COUNTER_ADVANCED` membatalkan staging tanpa mengubah root aktif. Kegagalan setelah `COUNTER_ADVANCED` menghasilkan `RECOVERY_REQUIRED`; sistem tidak boleh kembali ke generasi sebelumnya.

State tambahan:
- `REJECTED`: tanda tangan, identitas, rantai, waktu, atau generasi tidak valid.
- `RECOVERY_REQUIRED`: counter sudah maju tetapi aktivasi tidak selesai, atau state perangkat tidak konsisten.
- `LIMITED_MODE`: tidak ada monotonic counter atau sumber waktu tepercaya.

## Persyaratan implementasi dan pengujian berikutnya

- API platform monotonic counter dengan kontrak baca/compare-and-advance yang atomik.
- Penyimpanan staging dan aktivasi root atomik, aman terhadap symlink, TOCTOU, izin file, dan crash.
- Parser metadata kanonis dengan batas ukuran dan validasi ketat.
- Uji tanda tangan lama salah, proof-of-possession salah, fingerprint lama tidak cocok, generasi sama/turun/overflow, metadata kedaluwarsa, replay, duplikasi, crash pada setiap transisi, counter gagal, rollback snapshot, dan recovery multi-pihak.
- Uji integrasi pada perangkat dengan TPM/secure element nyata; simulasi tidak boleh dilaporkan sebagai proteksi hardware.
- Provisioning root awal, rotasi root, dan recovery key harus terdokumentasi dan dapat diaudit.

## Batasan saat ini

Implementasi Fase 414–418 memverifikasi tanda tangan root atas kebijakan kunci penerbit dan memeriksa status/masa berlaku kunci. Belum tersedia protokol rotasi root, monotonic counter, secure clock, provisioning/recovery authority, atau integrasi TPM/secure element. Karena itu, fitur pemasangan tetap harus fail-closed dan tidak boleh mengklaim anti-rollback perangkat keras.
