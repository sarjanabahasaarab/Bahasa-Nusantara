# Phase 204 — Inisialisasi GICv3 batch untuk CPU sekunder

## Tujuan
Menghubungkan status ONLINE dari descriptor CPU sekunder dengan helper GICv3 per-PE yang sudah tersedia, tanpa mengubah konteks distributor utama.

## Implementasi
- Preflight seluruh descriptor agar semua CPU berstatus ONLINE sebelum dispatch pertama.
- Menolak MPIDR target dan slot output duplikat.
- Meminta primitive platform menjalankan inisialisasi lokal pada PE target.
- Memakai helper GICv3 sekunder untuk menemukan Redistributor berdasarkan affinity MPIDR, membangunkannya, dan mengaktifkan CPU interface.
- Menyusun hasil pada objek sementara dan hanya menyalin output setelah semua flag kesiapan GIC tervalidasi.
- Mempertahankan hasil prefix yang sudah selesai jika CPU berikutnya gagal.

## Kontrak dispatcher
Callback dispatcher wajib menjalankan operasi secara sinkron pada CPU target yang disebutkan. Implementasi generik ini tidak menganggap pemanggilan callback biasa dari CPU utama otomatis berpindah konteks. Platform masih harus menyediakan mekanisme eksekusi pada PE target, pemetaan MMIO Device, dan akses ke register interface lokal yang benar.

## Batasan
Belum mengirim SGI/IPI, belum memasang handler interrupt, belum menghubungkan scheduler, dan bukan bukti interrupt antar-CPU berhasil pada QEMU atau perangkat fisik. Pengujian host menggunakan dispatcher dan register tiruan untuk menguji kontrak serta perilaku kegagalan.

## Validasi
Workflow khusus melakukan kompilasi strict C11 dan menguji batch sukses, preflight CPU duplikat, CPU offline, serta kegagalan pada item kedua tanpa merusak hasil item pertama.
