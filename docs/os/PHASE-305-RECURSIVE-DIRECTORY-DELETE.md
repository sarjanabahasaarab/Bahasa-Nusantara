# Fase 305 — Penghapusan Direktori Rekursif

Menambahkan penghapusan satu pohon direktori dalam satu transaksi metadata:
- Menolak root `/` dan menolak target yang bukan direktori.
- Menghapus direktori target beserta seluruh keturunannya dari salinan kandidat.
- Memanggil callback commit tepat satu kali untuk snapshot lengkap.
- Store aktif hanya diganti setelah callback sukses; kegagalan commit mempertahankan seluruh isi sebelumnya.

Pengujian mencakup direktori bertingkat, file dan subdirektori, root protection, target bukan direktori, dan kegagalan commit.

**Batasan:** callback commit harus terhubung ke jurnal metadata persisten Fase 303/304. Penghapusan metadata tidak menghapus blok data fisik; reclamation blok dan sinkronisasi allocator menjadi pekerjaan fase berikutnya.