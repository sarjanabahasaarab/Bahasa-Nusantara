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

## Initialisation et réutilisation de l'objet (correctif)
- Tout stockage neuf doit passer par `nus_pci_mmio_mapping_init` avant le premier appel à `create`.
- `create` refuse un objet dont l'état n'est pas `EMPTY` (code `-6`) et ne modifie aucun champ ni ressource existante.
- Un objet `ACTIVE`, `RESERVED` ou `RECOVERY_REQUIRED` doit être détruit/récupéré avant toute nouvelle création.
- Ne jamais appeler `init` sur un objet actif : l'initialisation est réservée au stockage neuf ou à un objet déjà `EMPTY`.
