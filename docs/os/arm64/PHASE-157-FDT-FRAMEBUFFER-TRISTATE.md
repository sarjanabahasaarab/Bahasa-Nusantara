# Phase 157 — Hasil parser FDT framebuffer tiga-keadaan

## Tujuan

Membedakan tiga kondisi yang sebelumnya tercampur menjadi nilai boolean:

- `VALID`: node `simple-framebuffer` ditemukan dan seluruh descriptor lolos validasi.
- `NOT_FOUND`: struktur FDT valid, tetapi tidak ada node framebuffer yang cocok. Ini kondisi normal pada mesin headless.
- `INVALID`: header/struktur FDT rusak, descriptor framebuffer tidak lengkap, rentang tidak aman, atau ditemukan lebih dari satu kandidat.

## Perubahan

- Menambahkan `nusantara_arm64_fdt_probe_simple_framebuffer()` dan enum hasil.
- Mempertahankan fungsi boolean lama sebagai wrapper kompatibilitas.
- Jalur boot ARM64 sekarang hanya menganggap `NOT_FOUND` sebagai kondisi opsional.
- Descriptor rusak menghasilkan sentinel `NUSANTARA_ARM64_FRAMEBUFFER_FAIL` dan menghentikan bootstrap, bukan diam-diam dianggap tidak ada.
- Pengujian kontrak mencakup hasil valid, tidak ditemukan, dan invalid.

## Batasan

Phase ini tidak mengaktifkan display, tidak membuat pemetaan virtual framebuffer, dan tidak mengubah atribut MMU. Reservasi RAM/MMIO tetap mengikuti Phase 155–156.
