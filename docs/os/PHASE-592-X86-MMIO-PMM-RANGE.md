# Phase 592 — Integrasi PMM dan pemetaan rentang MMIO PCI x86_64

## Implementasi
- Adapter `x86-page-table-pmm` menghubungkan alokasi frame tabel x86_64 ke PMM Phase 97. Setiap frame tabel diminta dari PMM, diterjemahkan ke alias kernel writable melalui resolver, lalu dibersihkan sebelum dipakai.
- Adapter `pci-mmio-x86-page-table` menghubungkan transaksi Phase 590 ke walker page-table Phase 591 untuk setiap halaman 4 KiB dalam rentang BAR.
- Pemetaan rentang berjalan berurutan. Jika satu halaman gagal, halaman yang berhasil dipasang sebelumnya dibatalkan secara terbalik.
- Backend menyimpan panjang prefix halaman yang benar-benar dipetakan. Retry cleanup hanya menyentuh halaman milik transaksi ini, sehingga PTE konflik yang sudah ada tidak ikut dihapus.
- Phase 590 diperketat: callback unmap harus idempoten; VA tetap ditahan pada status RECOVERY_REQUIRED sampai seluruh PTE dibersihkan.

## Kontrak backend yang masih diperlukan
- Resolver harus memberi alias kernel writable yang valid untuk setiap frame PMM.
- Callback invalidasi harus menyelesaikan INVLPG lokal dan TLB shootdown lintas CPU sebelum kembali.
- Callback VA reserve/release harus benar-benar mengelola rentang virtual kernel dan mendeteksi overlap.
- Semua perubahan PMM/page-table/VA wajib diserialisasi oleh pemanggil. PMM saat ini tidak menyediakan lock internal.
- Cache-type coordination dengan PAT/MTRR dan sinkronisasi platform belum diimplementasikan oleh adapter ini.

## Batas validasi
Pengujian host menggunakan PMM nyata dari kode proyek dan tabel halaman tiruan di memori host. Ini memverifikasi kontrak C dan rollback, bukan boot kernel, mapping hardware MMIO, enumerasi PCI, DMA, QEMU, atau perangkat fisik. PCI Memory Space dan Bus Master tetap tidak diaktifkan.
