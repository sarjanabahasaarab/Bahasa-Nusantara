# Phase 24 — ACPI Firmware Interface

Modul pembaca struktur ACPI yang memakai callback pembacaan memori fisik dari platform/kernel. Modul memvalidasi RSDP, RSDT/XSDT dan System Description Table (SDT), lalu menguraikan MCFG, MADT dan FADT.

## Fitur
- Validasi signature dan checksum RSDP v1/v2 (checksum dasar dan extended).
- Dukungan root table RSDT (alamat 32-bit) dan XSDT (alamat 64-bit).
- Pembacaan SDT dengan pemeriksaan panjang, batas maksimum 1 MiB dan checksum.
- Parsing MCFG: alamat ECAM, segment group, rentang bus, dan panjang jendela.
- Parsing MADT: Local APIC, I/O APIC, interrupt source override dan address override.
- Pembacaan field dasar FADT serta beberapa capability flags.
- Isolasi tabel anak yang rusak: tabel valid lain tetap dapat dibaca dan kegagalan dilaporkan.
- Integrasi entri MCFG dengan factory ECAM Phase 23.

## API
- `validasiRsdp(bytes)`
- `validasiTabelSdt(bytes, signature?)`
- `temukanRsdp({bacaMemori,kandidatAlamat})`
- `bacaTabelSdt({alamat,bacaMemori,signature?})`
- `uraikanMcfg(bytes)`, `uraikanMadt(bytes)`, `uraikanFadt(bytes)`
- `buatAcpiFirmware({bacaMemori,kandidatRsdp})` lalu `await inisialisasi()`.

Callback `bacaMemori(alamatBigInt, panjang)` harus mengembalikan tepat sejumlah byte yang diminta. Kernel/platform bertanggung jawab memetakan alamat fisik yang sah dan memeriksa area memori yang boleh dibaca. Alamat RSDP kandidat disediakan platform (misalnya hasil pencarian EBDA/BIOS); modul ini tidak melakukan akses fisik atau memindai memori tanpa izin.

## Pengujian
```sh
node --test os-mandiri/fase-24-acpi-firmware/test/acpi-firmware.test.js
node os-mandiri/fase-24-acpi-firmware/src/utama.js
```

## Batasan
Semua uji fase ini menggunakan fixture/snapshot sintetis. Belum ada pemindaian EBDA dan BIOS otomatis, parser AML/DSDT/SSDT, evaluasi namespace ACPI, metode _PIC/_PRT, enumerasi CPU lengkap, konfigurasi interrupt controller, manajemen daya, thermal, sleep/resume, atau akses firmware pada perangkat fisik. MADT/FADT parsing saat ini hanya mencakup subset field yang didokumentasikan. Callback baca memori fisik harus disediakan kernel; JavaScript Node tidak memperoleh akses fisik secara langsung.
