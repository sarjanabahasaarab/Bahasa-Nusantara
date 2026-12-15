# Phase 210 — GICv3 local SGI enable

## Tujuan
Melengkapi konfigurasi SGI lokal pada GIC Redistributor setiap PE. Pengiriman SGI (Phase 179) dan penerimaan melalui IRQ runtime (Phase 183) sudah tersedia, tetapi belum ada helper driver untuk mengatur Group-1, priority, dan enable bit SGI di GICR.

## Implementasi
- Menambahkan `nusantara_gicv3_enable_sgi(gic, intid)`.
- Hanya menerima SGI INTID 0–15.
- Memastikan Distributor dan Redistributor lokal sudah siap.
- Mengatur bit Group-1 pada GICR_IGROUPR0 tanpa mengubah bit SGI lain.
- Mengatur byte priority yang sesuai tanpa mengubah priority SGI lain.
- Menulis bit GICR_ISENABLER0 untuk SGI yang diminta.
- Menjalankan barrier setelah konfigurasi Group/priority dan setelah enable.

## Urutan pemakaian platform
1. Jalankan helper pada PE target setelah Redistributor target ditemukan dan dibangunkan.
2. Bind handler SGI melalui `nusantara_arm64_irq_runtime_bind_ipi()` sebelum SGI di-enable.
3. Panggil `nusantara_gicv3_enable_sgi()` pada konteks PE target.
4. Baru izinkan pengiriman SGI ke PE tersebut.

## Pengujian dan batasan
Host test memverifikasi register offset, preserve neighboring bits, priority byte lane, batas INTID, dan fail-closed saat Redistributor belum siap. Host test tidak membuktikan perilaku MMIO perangkat fisik atau QEMU. Pengaktifan SGI harus dilakukan pada Redistributor lokal PE target; helper ini tidak melakukan dispatch lintas-CPU, tidak memasang handler IRQ, dan tidak membuktikan SMP end-to-end.
