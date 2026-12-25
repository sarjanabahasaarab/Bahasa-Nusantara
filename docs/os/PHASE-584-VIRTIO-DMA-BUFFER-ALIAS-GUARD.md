# Phase 584 — Proteksi Alias Buffer DMA VirtIO

## Risiko
VirtIO Block memakai beberapa rentang memori DMA sekaligus: descriptor/available/used ring, header request, payload data, dan status. Jika rentang tersebut tumpang tindih secara fisik atau melalui alias virtual, perangkat dapat menimpa descriptor atau buffer request lain ketika DMA berlangsung.

## Perubahan
- Menambahkan `nus_dma_buffers_disjoint()` pada kontrak alokasi DMA bersama.
- Fungsi memeriksa rentang fisik dan virtual, termasuk overflow alamat, dan mengembalikan hasil yang eksplisit untuk rentang invalid, overlap, atau disjoint.
- Jalur submission READ/WRITE menolak setiap pasangan queue/header/data/status yang overlap.
- Jalur submission FLUSH menolak setiap pasangan queue/header/status yang overlap.
- Pengujian Phase 531 diperluas untuk kasus rentang berdampingan, overlap fisik, alias virtual, dan overflow.
- Workflow host VirtIO Block diperbarui untuk menautkan implementasi kontrak DMA bersama.

## Batasan
Pemeriksaan ini mengamankan pemisahan rentang buffer yang diberikan kepada driver. Ini tidak menggantikan allocator DMA platform, IOMMU, pemetaan bus-master PCI, cache maintenance, atau uji perangkat keras nyata.

## Pengujian
- `pengujian/os/uji_dma_buffer_fase531.c` dengan strict C11.
- Kontrak Phase 545, 547, 548, 549, dan 576 untuk memastikan jalur VirtIO Block tetap terbangun.
