# Phase 147 — ARM64 FDT Header Validation

## Tujuan

Membangun lapisan validasi awal untuk Flattened Device Tree (FDT) yang diteruskan firmware/bootloader ke kernel ARM64 melalui register x0.

## Implementasi

- Membaca header FDT v17 dengan pembacaan big-endian yang eksplisit.
- Memeriksa magic, ukuran total terhadap buffer yang tersedia, versi, alignment, dan rentang struktur/string.
- Memeriksa terminator reserve-map secara terbatas di dalam ukuran blob.
- Tidak memakai heap dan tidak melakukan dereferensi di luar panjang buffer yang diberikan.

## Batasan penting

Phase ini hanya memvalidasi header dan reserve-map. Belum mem-parsing node `/memory`, `/reserved-memory`, `/chosen`, maupun properti `reg`; belum menemukan RAM; belum membuat extent PMM; dan belum mengubah jalur boot `image.S`. Pointer x0 juga tetap harus berasal dari kontrak boot yang tepercaya dan panjang buffer harus dibatasi oleh sumber boot yang sah.

## Validasi

Workflow mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan uji magic, versi, alignment, panjang buffer, reserve-map, dan argumen invalid.
