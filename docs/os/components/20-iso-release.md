# Komponen 20 — Builder ISO, update dan release

## Status awal
**IMPLEMENTASI PARSIAL / TERUJI QEMU PADA JALUR TERTENTU — bukan bukti installer produksi.**

## Tanggung jawab
Build ISO yang dapat diulang, media BIOS/UEFI sesuai dukungan, manifest, checksum/signature, artifact CI, update, rollback, dan release notes.

## Area repository untuk diaudit
- `scripts/make-iso`
- `docs/os/PHASE-520-PC-ISO-RELEASE.md`
- `.github/workflows/iso-release-hardening-phase520.yml`
- Tes ISO branding dan release hardening.

## Dependensi
Kernel, boot chain, driver/storage yang diperlukan saat boot, installer/recovery, keamanan, seluruh komponen yang dikemas.

## Kontrak integrasi
- Input kernel harus ada dan lolos validasi format.
- Keluaran tidak boleh menimpa input atau artefak sumber.
- Build gagal tidak boleh mengganti artefak rilis valid sebelumnya.
- Manifest menyimpan versi, commit, target arsitektur, mode boot, dan checksum.
- Artifact hanya diberi label sesuai bukti; ISO bootable tidak boleh disebut installer permanen tanpa tes install-to-disk.

## Kriteria penerimaan
Build bersih dari checkout yang tercatat; BIOS/UEFI hanya untuk mode yang benar-benar didukung; checksum/signature diverifikasi; boot QEMU menghasilkan sentinel; installer diuji terpisah; update/rollback dan catatan rilis tersedia.

## Pengujian minimum
1. Uji shell syntax dan regresi builder.
2. Uji input hilang/rusak, path collision, dan build failure.
3. Verifikasi struktur ISO, boot catalog dan checksum.
4. Boot ISO dalam QEMU dan simpan serial log.
5. Uji install-to-disk dan boot-from-disk pada image disk virtual.
6. Uji update, rollback, dan verifikasi signature.

## Bukti wajib
Commit, toolchain version, perintah build, manifest, checksum, artifact ISO, QEMU serial log, image disk uji dan status tes.

## Riwayat
Dokumen ini menetapkan kontrak; belum menyatakan ISO installer produksi selesai.