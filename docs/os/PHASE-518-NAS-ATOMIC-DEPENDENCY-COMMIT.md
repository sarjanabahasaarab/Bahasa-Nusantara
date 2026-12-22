# Fase 518 — kontrak commit atomik dependensi NAS

## Tujuan
Menutup celah perubahan dependensi di antara pemeriksaan ulang UI dan commit pemasangan. Pemeriksaan di sisi antarmuka saja tidak dapat menjamin kondisi sistem tetap sama saat transaksi ditulis.

## Perubahan
- Kontrak host native API v1 kini mensyaratkan `periksaDependensi` dan `pasangDenganValidasiDependensi`.
- UI mengirim snapshot dependensi yang telah disetujui (ID, versi diminta, versi terpasang, dan status) bersama token pratinjau serta izin.
- Host wajib mengulang resolusi dan membandingkan snapshot di dalam transaksi commit yang sama; jika ada perbedaan, host harus membatalkan tanpa meninggalkan pemasangan parsial.
- Status kesiapan host wajib menyatakan `validasiDependensiSaatCommit: true`.
- API lama `pasang` tanpa validasi commit atomik tidak lagi diterima. Semua jalur gagal tetap tertutup.

## Kontrak implementasi native
Host native harus melakukan pemeriksaan berikut secara atomik sebelum commit:
1. Memastikan token pratinjau masih berlaku dan terikat pada paket yang sama.
2. Menghitung ulang dependensi dari sumber tepercaya dan membandingkannya dengan snapshot yang dikirim.
3. Memastikan versi terpasang dan status seluruh dependensi tidak berubah.
4. Memvalidasi izin pengguna, tanda tangan, hash/integritas, dan kebijakan platform.
5. Menulis jurnal transaksi, melakukan staging, lalu commit; kegagalan harus memicu rollback/pemulihan.
6. Mengembalikan hasil terstruktur dan catatan audit.

## Batas implementasi
Perubahan ini menetapkan kontrak dan gerbang UI. Repository saat ini belum membuktikan adanya implementasi host native yang menjalankan transaksi filesystem/paket secara atomik. Karena itu, fitur pemasangan tetap harus dianggap belum siap pada host yang belum mengimplementasikan API baru dan melaporkan kapabilitas commit atomik. Tes simulasi kontrak bukan bukti integrasi kernel atau perangkat nyata.

## Pengujian
`npx tsx pengujian/desktop/uji_pemeriksaan_dependensi_nas_fase516.ts`
`npm run lint`
`npm run build`


## Status implementasi host konkret
Status host konkret pada `src/host/paket/host-paket-nas.ts` kini melaporkan `verifikasiDependensi`, `jurnalTransaksi`, `pemulihanOtomatis`, `isolasiPaket`, dan `validasiDependensiSaatCommit` sebagai `false` secara eksplisit. Karena implementasi solver/commit atomik native belum tersedia, `tersedia` harus tetap `false`; kontrak UI atau pengujian tiruan tidak dianggap sebagai bukti implementasi produksi.
