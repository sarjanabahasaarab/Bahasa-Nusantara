# Phase 25 — Interrupt Controller

Implementasi pengendali interupsi NUSANTARA OS yang menghubungkan topologi MADT dari Phase 24, pemetaan IRQ/GSI, vector, handler, masking, dan penyelesaian EOI melalui backend.

## Jalankan
```sh
node --test os-mandiri/fase-25-interrupt-controller/test/interrupt-controller.test.js
node os-mandiri/fase-25-interrupt-controller/src/utama.js
```

## Antarmuka
- `buatPengendaliInterupsi({ backend, driverRegistry, vectorAwal, vectorAkhir })`
- `inisialisasi(madt, { jumlahPinIoApic })` menerima hasil `uraikanMadt` Phase 24.
- `aktifkan()`, `alokasikanVector()`, `daftarkanHandler()`, `daftarkanRute()`, `bukaMask()`, `pasangMask()`, `dispatch()`.
- Backend menyediakan `tulisLocalApic`, `tulisIoApic`, dan `kirimEoi`.

## Batasan
Backend simulasi hanya menguji alur perangkat lunak. Jumlah pin IO APIC harus diberikan platform (default 24), karena MADT tidak memuat jumlah redirection entry. Belum ada pembacaan register APIC fisik, MMIO, instruksi EOI native, IDT/ISR assembly, sinkronisasi SMP, routing MSI/MSI-X, atau verifikasi perangkat keras nyata. Integrasi driver memakai API Phase 21 bila diberikan.
