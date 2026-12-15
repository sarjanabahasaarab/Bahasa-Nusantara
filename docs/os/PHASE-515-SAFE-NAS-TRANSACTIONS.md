# Fase 515 — Gerbang transaksi pemasangan NAS yang aman

## Perubahan
Operasi pemasangan dan penghapusan NAS kini mensyaratkan host native melaporkan sembilan kontrol keamanan secara eksplisit:
- pemilih berkas native;
- otorisasi administrator;
- audit persisten;
- direktori instalasi terlindungi;
- trust store terlindungi;
- verifikasi dependensi;
- jurnal transaksi;
- pemulihan otomatis transaksi tertunda;
- isolasi paket/runtime.

Jika satu kontrol hilang, salah tipe, bernilai false, API tidak cocok, atau status host gagal dibaca, operasi tetap terkunci (fail closed). Kontrak status host versi 1 diperketat; host lama perlu diperbarui agar memenuhi seluruh kontrol.

## Batas tanggung jawab
Pemeriksaan UI hanya gerbang kebijakan. Host native tetap wajib memverifikasi tanda tangan dan hash dari snapshot paket yang sama, menyelesaikan dependensi sebelum perubahan, meminta persetujuan izin, melakukan staging di filesystem yang sama, mencatat tahapan jurnal secara persisten, memulihkan transaksi terputus sebelum operasi berikutnya, dan mengisolasi runtime. UI tidak menganggap deklarasi kemampuan sebagai bukti implementasi; audit dan uji host native tetap diperlukan.

## Pengujian
`npx tsx pengujian/desktop/uji_transaksi_pemasangan_nas_fase515.ts`
`npx tsx pengujian/desktop/uji_kesiapan_operasi_nas_fase400.ts`
