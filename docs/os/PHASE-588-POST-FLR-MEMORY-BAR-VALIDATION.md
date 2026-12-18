# Phase 588 — Validasi BAR memori PCI setelah FLR

## Tujuan
Melanjutkan verifikasi identitas Phase 587 dengan pemeriksaan read-only terhadap satu BAR yang telah diprogram firmware. Tujuannya memastikan driver tidak menganggap alamat BAR kosong atau BAR I/O sebagai jendela MMIO.

## Implementasi
- Memverifikasi Vendor ID dan Device ID melalui API pasca-FLR Phase 587.
- Membaca serta mendekode BAR melalui `nus_pci_cf8cfc_read_bar`.
- Menerima hanya BAR memori yang memiliki alamat dasar bukan nol.
- Menyimpan snapshot identitas perangkat, indeks BAR, alamat dasar, tipe 32/64-bit, dan atribut prefetchable.
- Menolak BAR I/O dan BAR memori yang belum dialokasikan.

## Batas keselamatan
API tidak melakukan sizing BAR (tidak menulis nilai semua-bit-satu), tidak memetakan alamat ke ruang virtual, tidak mengaktifkan Memory Space Enable atau Bus Master, tidak melakukan DMA, dan tidak mengakses register perangkat. Alamat dasar yang terbaca bukan bukti bahwa rentang tersebut aman atau telah dipetakan. Ukuran BAR tidak disimpulkan oleh API ini. Driver tetap harus mengelola hot-plug secara serial dan memvalidasi rentang serta pemetaan sebelum dereferensi.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan mock PCI configuration-space. Skenario meliputi BAR MMIO terpasang, BAR tidak dialokasikan, BAR I/O, identitas perangkat berbeda, indeks BAR tidak valid, keluaran null, dan keseimbangan lock. Pengujian ini bukan bukti perangkat PCI fisik atau QEMU.
