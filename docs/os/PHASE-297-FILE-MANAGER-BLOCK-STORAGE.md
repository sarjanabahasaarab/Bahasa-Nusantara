# Fase 297 — Adapter Penyimpanan Blok Pengelola Berkas

## Tujuan
Menyediakan abstraksi byte-addressed untuk media penyimpanan. Driver perangkat atau backend uji memasok callback baca, tulis, dan flush. Modul tidak mengasumsikan filesystem host maupun jenis pengendali tertentu.

## Implementasi
- Validasi perangkat, konteks, callback, dan kapasitas.
- Baca/tulis dengan pemeriksaan rentang aman terhadap overflow: offset tidak boleh melewati kapasitas dan panjang tidak boleh melebihi sisa kapasitas.
- Operasi panjang nol tidak memanggil driver.
- Kegagalan callback dipetakan menjadi status kesalahan I/O.
- Flush eksplisit meneruskan sinkronisasi cache kepada backend.

## Pengujian
Workflow khusus mengompilasi C11 dengan peringatan ketat serta AddressSanitizer/UndefinedBehaviorSanitizer. Skenario mencakup round-trip byte, batas kapasitas, offset ekstrem, buffer tidak valid, kegagalan baca/tulis/flush, dan perangkat tidak valid.

## Batasan
Ini baru adapter I/O, bukan filesystem persisten lengkap. Belum ada driver eMMC/NVMe/SD, partisi, allocator blok, jurnal, direktori persisten, atau pemetaan path ke blok. Metadata dan operasi Fase 275–296 masih memakai RAM. Penyimpanan berkas persisten belum siap sebelum filesystem dan driver perangkat terintegrasi serta diuji pada perangkat nyata.
