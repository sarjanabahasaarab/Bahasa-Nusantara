# Phase 22 — PCI/PCIe Device Discovery

Penemuan perangkat PCI/PCI Express melalui abstraksi pembacaan snapshot ruang konfigurasi 32-bit, dengan penghubung opsional ke Driver Registry Phase 21.

## Kemampuan
- Pemindaian bus 0–255, device 0–31, dan function 0–7 sesuai bit multifunction pada header function 0.
- Identifikasi BDF, Vendor ID, Device ID, revision, programming interface, class/subclass, header type, dan subsystem IDs.
- Pemetaan kelas umum ke kategori driver STORAGE, NETWORK, DISPLAY, AUDIO, USB, dan INPUT.
- Pembacaan BAR yang sudah dikonfigurasi: I/O, memory 32-bit, memory 64-bit, prefetchable, dan batas header type.
- Identifikasi PCI-to-PCI bridge dan secondary bus number.
- Integrasi pendaftaran perangkat yang dikenali ke Driver Registry Phase 21.
- Statistik, pencarian vendor/device, dan audit hasil pemindaian.

## Uji
```sh
node --test os-mandiri/fase-22-pci-device-discovery/test/pci-discovery.test.js
node os-mandiri/fase-22-pci-device-discovery/src/utama.js
```

## Batas keselamatan dan implementasi
Fase ini mengonsumsi fungsi pembaca konfigurasi yang disediakan platform. Belum menyediakan backend hardware ECAM/MMCONFIG atau legacy CF8/CFC, ACPI MCFG discovery, enumerasi topologi bridge rekursif, interrupt routing, DMA/IOMMU, atau aktivasi driver perangkat. BAR hanya dibaca dari snapshot yang sudah dikonfigurasi; fase ini sengaja tidak melakukan write-all-ones BAR sizing karena operasi tersebut memodifikasi konfigurasi perangkat dan harus dilakukan oleh backend kernel yang aman. Demo dan pengujian menggunakan perangkat PCI sintetis, bukan mesin fisik.
