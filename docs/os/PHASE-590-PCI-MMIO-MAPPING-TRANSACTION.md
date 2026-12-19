# Phase 590 — Transaksi pemetaan MMIO PCI

## Kontrak rollback yang diperketat pada Phase 592
- Callback `unmap` wajib idempoten: halaman yang sudah tidak terpetakan dianggap bersih.
- Jika callback `map` gagal, transaksi masuk `RECOVERY_REQUIRED` dan menjalankan unmap seluruh rentang sebelum VA boleh dilepas.
- Jika pembersihan gagal, reservasi VA tetap ditahan; `destroy` dapat dicoba ulang.
- ACTIVE hanya digunakan setelah seluruh callback map sukses. RESERVED berarti PTE sudah bersih; RECOVERY_REQUIRED berarti pembersihan masih harus diselesaikan.
- Kegagalan release mempertahankan reservasi untuk retry.

## Batas keselamatan
Backend produksi tetap wajib menyediakan reservasi VA bebas konflik, PTE Device/UC, izin supervisor, sinkronisasi TLB lintas CPU, dan pelepasan VA yang benar. Pemanggil wajib menserialisasi hot-plug serta perubahan page table. Transaksi ini tidak mengaktifkan PCI Memory Space/Bus Master, tidak melakukan DMA, dan tidak memverifikasi konflik BAR terhadap seluruh resource firmware/platform.

## Pengujian
Workflow host strict C11 memeriksa map, unmap, rollback gagal, retry cleanup, kegagalan release, VA alignment, dan metadata rentang. Backend tiruan bukan bukti QEMU atau perangkat fisik.
