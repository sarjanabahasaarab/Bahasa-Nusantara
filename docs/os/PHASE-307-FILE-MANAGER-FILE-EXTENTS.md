# Fase 307 — Pemetaan Extent Berkas

Menambahkan tabel pemetaan path berkas ke daftar extent (rentang blok fisik). Setiap registrasi:
- Memastikan path ada sebagai berkas pada metadata.
- Memastikan total blok sama dengan ukuran berkas yang dibulatkan ke ukuran blok.
- Memastikan semua blok sudah dialokasikan dan bukan blok cadangan.
- Menolak rentang tumpang tindih dengan extent berkas lain maupun extent lain pada berkas yang sama.
- Menyimpan salinan kandidat melalui callback atomik; peta aktif hanya berubah setelah callback sukses.

Callback wajib menyimpan seluruh tabel secara tahan crash (misalnya melalui redo journal). Fase ini belum mengintegrasikan callback ke jurnal metadata bawaan, belum mengubah operasi delete/move agar otomatis memperbarui peta, dan belum membebaskan blok. Integrasi penghapusan akan dikerjakan pada fase berikutnya.
