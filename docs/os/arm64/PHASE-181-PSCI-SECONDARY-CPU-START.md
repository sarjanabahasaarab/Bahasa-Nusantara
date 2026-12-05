# Phase 181 — Orkestrasi PSCI CPU_ON untuk CPU sekunder

## Tujuan

Menghubungkan descriptor handoff Phase 178 dengan kontrak PSCI CPU_ON Phase 177, sehingga CPU boot dapat menerbitkan descriptor terlebih dahulu lalu meminta firmware menyalakan PE target dengan alamat entry dan context ID yang ditentukan platform.

## Implementasi

- Menambahkan API transport-testable dan API native AArch64 untuk memulai CPU sekunder.
- Memastikan descriptor valid dan berada pada state PREPARED sebelum permintaan firmware.
- Mewajibkan callback publikasi descriptor. Platform bertanggung jawab melakukan cache clean ke point of coherency serta barrier yang sesuai sebelum CPU target dilepas.
- Meneruskan target MPIDR, alamat entry fisik, dan context ID fisik descriptor ke PSCI CPU_ON 64-bit.
- Memvalidasi alignment descriptor fisik 64-byte dan entry 4-byte.
- Mempertahankan nilai balik mentah firmware, termasuk error PSCI seperti ALREADY_ON.

## Kontrak alamat dan koherensi

API tidak menebak translasi virtual-ke-fisik. Pemanggil wajib memberikan descriptor_phys dan entry_phys yang benar. Karena trampoline membaca descriptor langsung dari context ID, platform wajib menjamin descriptor dapat diakses pada alamat yang sama oleh CPU sekunder pada tahap awal (misalnya identity mapping sementara atau mekanisme pemetaan awal yang ekuivalen). Entry harus executable pada konteks translasi awal CPU sekunder.

Callback publikasi wajib membersihkan cache descriptor ke point of coherency dan menjalankan barrier yang dibutuhkan platform. Implementasi ini belum menyediakan cache-maintenance universal karena operasi tersebut bergantung pada tahap MMU/cache dan kebijakan platform.

## Arti hasil

NUSANTARA_ARM64_SECONDARY_START_OK berarti permintaan PSCI berhasil dikirim melalui transport. Nilai PSCI mentah tetap berada di psci_result. Status ini tidak berarti CPU telah mencapai ONLINE. CPU sekunder baru mempublikasikan ONLINE setelah menjalankan trampoline dan bootstrap per-CPU Phase 178.

## Menunggu status ONLINE (Phase 195) dan orkestrasi bounded (Phase 196)

API `nusantara_arm64_secondary_wait_online()` melakukan polling acquire terbatas terhadap state descriptor. Hasilnya membedakan ONLINE, FAILED, timeout, dan argumen tidak valid. Polling dibatasi agar CPU boot tidak dapat menunggu tanpa batas jika firmware menerima CPU_ON tetapi CPU target tidak mencapai trampoline.

API `nusantara_arm64_secondary_start_and_wait_with_transport()` menyatukan publikasi descriptor, permintaan PSCI CPU_ON, pemeriksaan hasil firmware, dan bounded wait. Nilai PSCI nonzero (termasuk ALREADY_ON) menghasilkan status FIRMWARE_REJECTED dan tidak ditafsirkan sebagai startup baru yang berhasil. Timeout dan kegagalan bootstrap dibedakan dari penolakan firmware.

Status WAIT_ONLINE hanya membuktikan bootstrap per-CPU selesai. API ini tidak membuktikan GIC Redistributor/CPU interface siap, IRQ aktif, scheduler berjalan, atau task dieksekusi pada CPU sekunder. Pemanggil tetap harus menginisialisasi tahap-tahap tersebut sebelum mempublikasikan CPU sebagai scheduler-available.

## Pengujian

Pengujian Phase 178 juga memeriksa observasi ONLINE, timeout pada descriptor yang tetap PREPARED, penolakan poll limit nol, dan state descriptor rusak. Pengujian pengujian/os/uji_arm64_psci_secondary_start_fase181.c memeriksa urutan publikasi sebelum PSCI, pemetaan argumen MPIDR/entry/context ID, preservasi hasil firmware, penolakan descriptor fisik tidak aligned, penolakan descriptor yang tidak lagi PREPARED, keberhasilan start-and-wait dengan bootstrap mock, timeout jika CPU tidak bootstrap, dan pembedaan error firmware.

## Batasan yang belum diselesaikan

- Integrasi pemanggilan ini ke boot-main dan enumerasi topology dari FDT/ACPI.
- Pemetaan fisik/virtual awal yang konkret untuk platform QEMU virt dan perangkat.
- Cache maintenance dan coherency yang benar-benar diimplementasikan untuk platform target.
- Kebijakan PSCI_ALREADY_ON dan retry CPU_ON tetap menjadi tanggung jawab platform.
- Inisialisasi GIC Redistributor per CPU, SGI/IPI handler, dan scheduler SMP.
- Pembuktian end-to-end QEMU multi-core dan perangkat fisik.

Pengujian host hanya memvalidasi kontrak orkestrasi melalui mock transport, bukan membuktikan firmware menyalakan CPU.