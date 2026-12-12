# Fase 306 — Pelepasan Blok Penyimpanan

Menambahkan primitive pelepasan blok berdasarkan daftar ID blok eksplisit. Tidak menebak alamat blok dari ukuran file karena metadata file belum menyimpan pemetaan extent/blok.

Seluruh ID divalidasi sebelum perubahan: batas, blok cadangan, status sudah bebas, dan duplikasi. Bitmap kandidat dibuat di scratch dan diserahkan sekali ke callback penyimpanan atomik. Bitmap aktif baru berubah setelah callback berhasil. Callback wajib menjamin commit atomik, idealnya dengan redo journal.

Batasan: belum ada pengaitan blok ke entri metadata, transaksi gabungan metadata+bitmap yang tahan crash, atau driver eMMC/NVMe/SD. Pemanggil harus memastikan daftar blok memang dimiliki objek yang dihapus. Pengujian memakai Clang C11, peringatan ketat, ASan, dan UBSan.
