# Phase 23 — PCI Bus Driver dan Hardware Access Layer

Lapisan akses konfigurasi PCI yang dapat menggunakan backend ECAM/MMCONFIG, CF8/CFC x86 mechanism #1, atau backend simulasi. Adapter pembacaan DWORD kompatibel dengan PCI Discovery Phase 22.

## Kemampuan
- Perhitungan alamat ECAM 1 MiB per bus, 32 KiB per device, 4 KiB per function, dan offset register.
- Dukungan segment group dan bus start/end sebagaimana entri ACPI MCFG yang telah diparsing platform.
- Adapter CF8/CFC untuk ruang konfigurasi 256 byte pertama pada PCI segment 0.
- Akses register 8/16/32-bit dengan ekstraksi dan read-modify-write sub-DWORD.
- Validasi BDF, rentang bus, offset, alignment, nilai register, dan lebar akses.
- Kebijakan tulis allowlist; secara default hanya register Command DWORD pada offset 0x04 yang dapat ditulis.
- Adapter baca DWORD untuk Phase 22 serta backend simulasi untuk pengujian.

## API ringkas
- `buatEcam({basis,busAwal,busAkhir,segmen,bacaMemori32,tulisMemori32})`
- `buatCf8Cfc({bacaPort32,tulisPort32})`
- `buatPciAccess({backend})`
- `buatEcamDariMcfg({entri,bacaMemori32,tulisMemori32})`

Callback ECAM menerima alamat fisik BigInt. Callback CF8/CFC menerima nomor port dan nilai DWORD. Pemetaan ACPI MCFG (parsing tabel checksum dan reservasi memori) harus disediakan platform sebelum membuat backend.

## Pengujian
```sh
node --test os-mandiri/fase-23-pci-hardware-access/test/pci-access.test.js
node os-mandiri/fase-23-pci-hardware-access/src/utama.js
```

## Batasan
Kode ini adalah abstraksi dan adapter software. Callback ECAM harus dipasang oleh kernel setelah memetakan MMIO dengan benar; callback CF8/CFC harus memakai instruksi I/O privileged x86 yang hanya boleh berjalan di ring 0. JavaScript Node tidak memiliki akses port I/O privileged atau pemetaan MMIO fisik langsung. Belum ada parser ACPI MCFG, deteksi chipset/host bridge, penguncian akses lintas CPU, interrupt routing, DMA/IOMMU, sizing BAR, atau sertifikasi perangkat fisik. Backend simulasi bukan bukti akses perangkat keras.
