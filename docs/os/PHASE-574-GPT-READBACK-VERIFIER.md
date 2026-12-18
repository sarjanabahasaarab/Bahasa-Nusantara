# Phase 574 — Verifikasi baca-balik metadata GPT

## Hasil
Menambahkan verifier read-only untuk tiga kelompok metadata:
- GPT cadangan: tabel entri dan header cadangan.
- GPT primer: tabel entri dan header primer.
- Protective MBR.

Setiap rentang dibaca kembali melalui kontrak BlockDevice, lalu dibandingkan byte demi byte dengan rencana transaksi. Verifier memeriksa kapasitas dan ukuran sektor terhadap snapshot rencana serta melaporkan jumlah rentang, byte, dan LBA yang diverifikasi.

## Batas keselamatan
Verifier tidak menulis, flush, memformat, atau mengubah perangkat. Pemanggil harus memastikan penulisan dan flush telah selesai sebelum verifikasi. Pengujian memakai perangkat memori palsu, bukan disk fisik atau QEMU. Ini belum membuktikan driver blok nyata, ketahanan kehilangan daya, atau kelayakan ISO instalasi.

## Pengujian
Menguji verifikasi backup, primary, protective MBR, perubahan byte, kapasitas, dan ukuran sektor untuk 512/4096 byte.
