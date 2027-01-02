# Phase 835 — Preservasi argumen syscall saat diagnostik

## Tujuan
Memastikan jalur bootstrap `SYS_PROCESS_ID` dan `SYS_CONSOLE_WRITE` menyimpan register argumen `RSI` dan `RDI` sebelum memanggil helper diagnostik serial, lalu memulihkannya setelah helper selesai.

## Cakupan
- Memeriksa urutan simpan `RSI` dan `RDI`.
- Memastikan alamat pesan diagnostik disiapkan setelah penyimpanan register.
- Memastikan pemanggilan helper serial terjadi sebelum pemulihan register.
- Memeriksa urutan pemulihan `RDI` lalu `RSI`.
- Dua push dan dua pop mempertahankan alignment stack relatif terhadap frame syscall yang sudah ada.

## Batasan
Pengujian ini memeriksa bytecode yang dihasilkan encoder. Ini bukan bukti eksekusi hardware, bukan pengujian seluruh register ABI, dan bukan pengganti validasi QEMU. Tidak ada perubahan pada handler syscall produksi.
