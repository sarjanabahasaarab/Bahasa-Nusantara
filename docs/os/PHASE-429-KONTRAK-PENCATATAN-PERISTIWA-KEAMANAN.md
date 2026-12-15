# Fase 429 — Kontrak Pencatatan Peristiwa Keamanan

## Tujuan
Menyediakan satu kontrak data dan pencatat yang dapat dipakai layanan host untuk melaporkan peristiwa keamanan secara konsisten lintas domain.

## Domain yang dikenali
- `paket_nas`
- `jaringan_dns`
- `firewall`
- `driver`
- `layanan_sistem`

Daftar domain adalah kosakata kontrak, bukan bukti bahwa semua penyedia domain sudah terpasang.

## Kontrak peristiwa
Setiap peristiwa wajib memuat domain, identitas sumber, aksi, hasil (`berhasil`, `gagal`, atau `ditolak`), waktu ISO-8601 dengan zona waktu, dan ringkasan singkat. Versi kontrak saat ini adalah 1.

Pencatat:
- menolak domain, identitas, aksi, hasil, waktu, dan ringkasan yang tidak valid;
- menormalkan waktu menjadi UTC;
- menyensor pola rahasia umum dan jalur lokal pada ringkasan;
- mengurutkan operasi tulis melalui antrean agar urutan pemanggilan dipertahankan;
- meneruskan kegagalan penyimpanan kepada pemanggil dan tetap mengizinkan operasi antrean berikutnya.

## Batas keamanan dan integrasi
Penyimpan wajib berasal dari proses host tepercaya. Renderer tidak boleh diberi akses tulis langsung. Pemanggil harus mencatat peristiwa dari operasi nyata, bukan membangkitkan aktivitas berdasarkan tampilan UI.

Kontrak ini belum memasang penyimpan persisten, belum menghubungkan DNS/firewall/driver/layanan sistem, dan belum menjadikan jurnal tahan manipulasi. Kegagalan pencatatan harus ditangani oleh pemilik operasi sensitif sesuai kebijakan fail-closed masing-masing; modul ini tidak mengklaim operasi sistem dibatalkan otomatis.

Penyedia nyata baru boleh dinyatakan aktif setelah integrasi host, penyimpanan, kontrol akses, integritas jurnal, retensi, serta pengujian platform selesai.
