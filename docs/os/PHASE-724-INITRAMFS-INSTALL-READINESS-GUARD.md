# Phase 724 — Gerbang kontrak initramfs untuk instalasi PC

## Perubahan
- Menambahkan `scripts/verify-system-initramfs.py` untuk membaca arsip CPIO newc 070701 secara ketat.
- Memastikan trailer CPIO ada, nama entri aman, tidak ada duplikasi, dan tipe entri hanya regular file/directory.
- Mewajibkan `/init` berupa berkas reguler, executable, dan tidak kosong serta `/etc/nusantara-release` tersedia.
- Installer bootloader menjalankan pemeriksaan sebelum membuat backup atau menulis disk. Jika kontrak gagal, proses berhenti dan disk tidak disentuh.
- Validator ikut disertakan pada media ISO di direktori `/installer`.
- Menambahkan pengujian untuk arsip valid, `/init` hilang, dan jalur traversal.

## Batas penting
Phase 724 adalah gerbang keselamatan dan validasi kontrak, bukan implementasi init userspace. Seed yang ada saat ini belum memuat `/init`, sehingga installer sekarang akan menolak instalasi seed tersebut secara aman. Kernel juga belum dibuktikan mengeksekusi `/init` dari initramfs. Jangan membuat rilis installer produksi sampai userspace init yang nyata, jalur boot kernel-ke-init, rootfs persisten, dan instalasi/reboot end-to-end selesai diuji.

## Pengujian
`python3 pengujian/build/uji_verify_system_initramfs_fase724.py`

Workflow Phase 581 menjalankan tes ini sebagai bagian dari gerbang ISO PC.
