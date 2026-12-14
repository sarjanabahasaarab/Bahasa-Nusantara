# Kriteria Penerimaan Phase 41 — Store Publishing & Digital Signing

## Matriks Kriteria
1. **Penandatanganan & verifikasi JWT RS256 (Google Play) + ES256 (App Store Connect) melalui HTTP REST loopback**: TERPENUHI dengan verifikasi tanda tangan kriptografis nyata.
2. **Manajemen track/TestFlight, metadata multi-bahasa, aset grafis, & validasi kepatuhan kebijakan toko**: TERPENUHI pada tingkat implementasi dan pengujian otomatis.
3. **Gerbang persetujuan eksplisit (`--setujui` CLI & blokade auto-approve produksi di `ReleasePipeline`)**: TERPENUHI.
4. **Keamanan kredensial (penyamaran log/PEM/query-token, pemindai anti-hardcode, penolakan URL HTTP eksternal)**: TERPENUHI; suite Phase 41 lulus **138/138**.
5. **Unggahan aktual ke akun produksi Google Play Console / Apple App Store Connect**: BELUM DIVERIFIKASI. Belum ada kredensial produksi yang digunakan; alur Transporter sudah terhubung ke CLI asinkron, tetapi eksekusi unggah produksi belum diuji.

## Bukti CI Terbaru
- Commit `main`: `e5514ae9ec9d50af0a991b0438a88eb633ff09e0`.
- Workflow khusus: [NUSANTARA Mobile Publishing Phase 41 — run 49415408499](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/49415408499) — BERHASIL.
- TypeScript typecheck: BERHASIL.
- `npm run test:publikasi-v41`: **138/138 lulus**.
- Regresi dispatcher utama `nusantara mobile store ios upload`, validasi SemVer sah/tidak sah, dan validasi berkas IPA: LULUS.
- Pengujian memakai HTTP loopback dan kunci uji yang dibuat saat runtime; ini bukan bukti koneksi atau unggahan ke akun toko produksi.

## Status Akhir Fase
**`PARTIAL`** — Implementasi signing JWT kriptografis, integrasi REST loopback, keamanan kredensial, gerbang persetujuan rilis, runner Transporter, dan jalur CLI asinkron telah diuji otomatis. Publikasi aktual ke akun Google Play dan App Store Connect belum diverifikasi. Laporan baru secara default berstatus `belum_dimulai`, skor kepatuhan 0, tanpa lokasi artefak atau identitas akun rekaan.
