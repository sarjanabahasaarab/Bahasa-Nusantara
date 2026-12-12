# Fase 304 — Transaksi Direktori

Modul ini menyediakan pemindahan dan penggantian nama direktori dengan pembaruan seluruh jalur keturunannya dalam satu kandidat snapshot. Penghapusan hanya diizinkan untuk direktori kosong. Setiap perubahan diserahkan ke callback commit agar lapisan penyimpanan dapat menulis snapshot melalui jurnal metadata Fase 303; store RAM baru diperbarui setelah callback sukses.

Batasan: callback harus benar-benar mengimplementasikan commit jurnal atomik; modul ini tidak menganggap callback palsu sebagai jaminan durability. Penghapusan rekursif belum diaktifkan.