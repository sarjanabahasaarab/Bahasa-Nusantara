# Phase 209 — Secondary CPU GICv3 and IPI readiness

## Tujuan
Menyediakan satu tahap eksplisit setelah CPU sekunder mencapai bootstrap ONLINE: inisialisasi GIC lokal pada masing-masing PE, lalu siapkan mailbox IPI yang cocok dengan logical ID dan MPIDR CPU tersebut.

## Perubahan
- Menambahkan `secondary-cpu-services.h/.c`.
- Memvalidasi seluruh descriptor ONLINE, output GIC, mailbox 64-byte aligned, MPIDR, logical ID, dan keunikan sebelum dispatch.
- Menggunakan dispatcher GICv3 yang wajib menjalankan operasi pada PE target secara sinkron.
- Mailbox baru diinisialisasi setelah seluruh GIC lokal pada batch berhasil.
- Pengujian sukses dua CPU dan kegagalan GIC pada CPU kedua.

## Batasan
- Dispatcher pada pengujian adalah mock; belum membuktikan eksekusi lintas-PE.
- Belum memasang handler SGI pada vector/exception router, belum mengirim IPI nyata, dan belum mengaktifkan scheduler SMP.
- Pemanggil tetap bertanggung jawab atas pemetaan MMIO, cache coherency, barrier, serta umur buffer.
