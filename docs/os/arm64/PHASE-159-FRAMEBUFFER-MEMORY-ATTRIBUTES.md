# Phase 159 — Atribut Memori Framebuffer ARM64

## Tujuan

Memilih atribut stage-1 translation yang sesuai dengan klasifikasi framebuffer Phase 155:

- RAM-backed: MAIR AttrIdx 2, Normal Non-cacheable (byte MAIR 0x44).
- Device/MMIO: MAIR AttrIdx 1, Device-nGnRE (byte MAIR 0x04).

Kedua jalur dipetakan kernel read/write dan PXN+UXN.

## Implementasi

- Menambahkan `nusantara_arm64_mmu_map_framebuffer_device_page()`.
- Menambahkan `nusantara_arm64_framebuffer_map_range_with_kind()` untuk memilih atribut berdasarkan `nusantara_arm64_framebuffer_memory_kind_t`.
- Mempertahankan `nusantara_arm64_framebuffer_map_range()` sebagai kompatibilitas RAM-backed.
- Memeriksa nilai MAIR aktif yang disiapkan oleh `nusantara_arm64_mmu_mair_value()`: AttrIdx 0 = 0xff, AttrIdx 1 = 0x04, AttrIdx 2 = 0x44.
- Menguji AttrIdx, izin PXN/UXN, rentang multi-halaman, dan penolakan jenis memori yang tidak dikenal.

## Batasan keselamatan

API pemetaan ini belum dipanggil oleh jalur boot. Pemanggil tetap harus memakai hasil klasifikasi PMM yang benar, memastikan MAIR tersebut benar-benar dipasang sebelum mengaktifkan descriptor, menyediakan jendela VA yang dicadangkan, dan menghindari alias dengan atribut memori yang bertentangan. Tidak ada klaim bahwa framebuffer sudah tampil di layar atau diuji pada perangkat fisik.

## Validasi

Workflow GitHub Actions menjalankan kompilasi C11 ketat (`-Wall -Wextra -Werror -pedantic`) dan uji kontrak Phase 159.
