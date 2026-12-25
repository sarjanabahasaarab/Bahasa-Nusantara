# Phase 587 — Formatter filesystem v3 dengan otorisasi eksplisit

## Perilaku

- Mewajibkan target partition slice dengan geometri tepat, identitas perangkat 16-byte, serta konfirmasi eksplisit yang mengulang start LBA, kapasitas partisi, block size, dan device identity.
- Membangun bitmap yang menandai seluruh metadata, journal, dan padding di luar kapasitas sebagai allocated.
- Membuat inode root directory v2 (inode number dari layout, mode 0755, link count 2), inode-table image yang zero-filled, dan directory region kosong.
- Menginisialisasi journal header kosong dan flush sebelum memulai metadata transaction.
- Menggunakan Phase 586 untuk mengomit bitmap + inode table + directory region sebagai satu redo transaction.
- Menulis superblock v3 ke partition-relative LBA 0 paling akhir, lalu flush. Jika publikasi superblock gagal, volume tidak dapat di-mount; format yang sama dapat diulang setelah pemeriksaan target dan konfirmasi ulang.

## Prasyarat dan batas

- Journal harus menampung seluruh metadata transaction (jumlah block bitmap + inode table + directory + satu header). Layout planner yang hanya menyediakan 12 block journal biasanya tidak cukup.
- Caller harus memberikan device identity yang benar dari enumerasi perangkat tepercaya dan block-device slice yang benar-benar membatasi akses ke partisi. Konfirmasi phrase adalah guard aplikasi/UI, bukan mekanisme kriptografi atau pengganti privilege model.
- Flush harus menjamin data sebelumnya stabil di media. Atomicity power-loss pada header journal memerlukan dukungan atomic block write dari perangkat.
- Formatter menginisialisasi filesystem kosong; belum menyalin rootfs, membuat EFI System Partition, memasang bootloader, atau menjalankan installer end-to-end.
- Operasi ini destruktif. Jangan panggil tanpa target yang dipilih dan konfirmasi eksplisit pengguna pada lapisan installer.
