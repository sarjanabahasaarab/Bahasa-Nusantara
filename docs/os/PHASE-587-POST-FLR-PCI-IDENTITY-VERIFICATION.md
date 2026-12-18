# Phase 587 — Verifikasi identitas PCI setelah FLR

## Tujuan
Menyediakan pemeriksaan read-only setelah interval tunggu FLR. Kernel harus memastikan BDF masih menunjuk fungsi PCI yang identitas Vendor ID dan Device ID-nya sesuai dengan perangkat yang sedang dipulihkan.

## Implementasi
- Membaca Vendor ID, Device ID, PCI Command, Revision ID, Programming Interface, Subclass, Class Code, dan Header Type dalam satu critical section transport CF8/CFC.
- Menolak fungsi yang tidak hadir (Vendor ID 0 atau 0xFFFF).
- Menolak perubahan Vendor ID atau Device ID dibanding identitas yang diharapkan.
- Menolak kondisi ketika PCI Command.Bus Master masih aktif.
- Mengembalikan snapshot hanya setelah seluruh pemeriksaan berhasil.

## Batas keselamatan
API ini hanya membaca configuration space. API tidak menguji datapath internal, tidak memetakan ulang BAR, tidak membangun ulang VirtIO queue, tidak memvalidasi DMA, dan tidak mengaktifkan interrupt atau Bus Master. Snapshot yang valid bukan bukti perangkat siap digunakan. Pengaktifan DMA tetap memerlukan pemetaan BAR, buffer DMA, queue yang telah dikonfigurasi, dan validasi driver terpisah.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan mock config-space. Kasus mencakup identitas cocok, identitas berubah, fungsi tidak hadir, Bus Master aktif, BDF tidak valid, ID ekspektasi tidak valid, dan output null. Tidak mengklaim pengujian QEMU atau perangkat fisik.
