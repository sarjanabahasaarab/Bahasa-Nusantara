# Phase 810 — Initramfs Process-Image Link Gate

## Tujuan

Menjadikan API Phase 809 sebagai bagian dari kontrak build kernel native, bukan sekadar fungsi yang kebetulan dikompilasi.

## Perubahan

- Build kernel wajib menemukan simbol `nus_x86_64_process_image_create_from_initramfs`.
- Manifest native mencatat bahwa pembaca `/init` telah dikompilasi, ditautkan, dan diperiksa simbolnya.
- Manifest secara eksplisit tetap menyatakan bahwa fungsi tersebut belum dipanggil oleh jalur boot.
- Uji process-image menolak `/init` tanpa bit izin eksekusi, path yang tidak ada, dan buffer scratch yang terlalu kecil sebelum membuat process image.

## Batas integrasi

Gate ini tidak mengaktifkan perpindahan ke Ring 3. Bootstrap belum membangun dan menghubungkan seluruh objek hidup untuk PMM, page table/address space, stack kernel, scheduler task, TSS, CPU-local syscall state, serta mekanisme transfer kontrol. Karena itu status runtime tetap `false` dan sentinel boot kernel tidak boleh dianggap sebagai bukti bahwa userspace `/init` telah berjalan.

## Validasi

- Pengujian Phase 732 mencakup jalur initramfs → buffer scratch → ELF64 process image dan kegagalan input.
- Build kernel native memeriksa simbol API baru sebelum menghasilkan payload.
- Hasil CI harus diperiksa pada PR; status build tidak disimpulkan hanya dari keberadaan perubahan.
