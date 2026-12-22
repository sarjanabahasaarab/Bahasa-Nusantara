# Paket Kerja 20 Komponen NUSANTARA OS PC

Status: **kerangka spesifikasi komponen dibuat; implementasi dan integrasi belum dinyatakan selesai.**

Dokumen ini memecah audit induk menjadi 20 berkas kerja mandiri. Setiap berkas mendefinisikan ruang lingkup, dependensi, kontrak integrasi, kriteria penerimaan, dan bukti yang wajib disimpan.

## Aturan pengerjaan
1. Audit kode yang sudah ada sebelum menambah modul; gunakan implementasi yang sehat, jangan membuat duplikat.
2. Jangan menganggap berkas yang ada berarti fitur sudah berfungsi.
3. Komponen boleh berstatus RANCANGAN, PARSIAL, OTOMATIS, QEMU, FISIK, atau SIAP RILIS hanya dengan bukti.
4. Setiap perubahan kode harus memiliki tes regresi. Uji destruktif installer hanya pada disk virtual/mesin uji khusus.
5. Integrasi dilakukan bertahap sesuai dependensi. Perubahan penghapusan harus disertai bukti tidak ada pemakai dan uji regresi.
6. Jangan klaim ISO siap instalasi permanen sebelum install-to-disk, boot-from-disk, persistensi, recovery, dan perangkat target lulus.

## Daftar komponen
1. [Bootloader dan rantai boot](./01-boot-chain.md)
2. [Kernel mandiri](./02-kernel.md)
3. [Manajemen memori](./03-memory.md)
4. [Proses, thread, scheduler dan CPU](./04-process-scheduler.md)
5. [Interupsi, timer dan firmware](./05-interrupt-firmware.md)
6. [Deteksi perangkat keras dan bus](./06-hardware-bus.md)
7. [Kerangka driver native](./07-native-drivers.md)
8. [Driver penyimpanan](./08-storage.md)
9. [Sistem berkas persisten](./09-filesystem.md)
10. [Grafis dan tampilan](./10-graphics.md)
11. [Keyboard, mouse dan HID](./11-input-hid.md)
12. [Jaringan](./12-network.md)
13. [Audio](./13-audio.md)
14. [USB dan periferal](./14-usb-peripherals.md)
15. [Manajemen daya](./15-power.md)
16. [Layanan sistem dan IPC](./16-services-ipc.md)
17. [Keamanan sistem](./17-security.md)
18. [Desktop dan aplikasi bawaan](./18-desktop-apps.md)
19. [Installer, partisi dan pemulihan](./19-installer-recovery.md)
20. [Builder ISO, update dan release](./20-iso-release.md)

## Urutan integrasi
Boot/firmware → kernel/memori/interrupt → bus/driver → storage/filesystem → proses/IPC/keamanan → input/grafis/jaringan/audio/USB/daya → desktop → installer/recovery → ISO/release.

Urutan dapat berubah bila audit dependency graph menunjukkan prasyarat lain.

## Implementasi kode mandiri — fondasi 1–20

Cabang kerja `feature/komponen-01-20-native-foundations` menambahkan modul C11 kecil yang berdiri sendiri pada `src/runtime/os/components/`. Modul-modul ini sengaja belum didaftarkan atau dihubungkan ke kernel, driver, desktop, installer, maupun service lain.

| Komponen | Kode mandiri yang ditambahkan |
|---|---|
| 1. Boot chain | `01-boot-chain.[ch]` — pembacaan tag boot dengan pemeriksaan batas |
| 2. Kernel | `02-kernel-contract.[ch]` — validasi kontrak handoff, entry, dan stack |
| 3. Memori | `03-memory-range.[ch]` — validasi rentang, containment, dan overlap |
| 4. Scheduler | `04-scheduler.[ch]` — antrean tugas prioritas tetap dan pemilihan runnable |
| 5. Interrupt | `05-interrupt-gate.[ch]` — pembentukan descriptor IDT x86_64 |
| 6. Bus | `06-pci-resource.[ch]` — validasi dan konflik rentang resource PCI |
| 7. Driver | `07-driver-match.[ch]` — pencocokan identitas PCI dengan tabel dukungan |
| 8. Storage | `08-block-range.[ch]` — validasi rentang LBA terhadap kapasitas perangkat |
| 9. Filesystem | `09-filesystem-path.[ch]` — validasi path absolut dan traversal |
| 10. Grafis | `10-framebuffer.[ch]` — validasi pitch, pixel format, dan ukuran buffer |
| 11. HID | `11-hid-key.[ch]` — validasi event keyboard HID |
| 12. Jaringan | `../network/ipv4.[ch]` — Ethernet/VLAN/IPv4/UDP parser dan checksum |
| 13. Audio | `13-audio-pcm.[ch]` — validasi format PCM dan ukuran frame |
| 14. USB | `14-usb-descriptor.[ch]` — pembacaan descriptor USB dengan bounds check |
| 15. Daya | `15-power-state.[ch]` — validasi transisi state daya |
| 16. IPC | `16-ipc-frame.[ch]` — validasi header, panjang, dan batas frame |
| 17. Keamanan | `17-capability.[ch]` — pemeriksaan subject/object/rights/generation |
| 18. Desktop/aplikasi | `18-app-manifest.[ch]` — validasi identifier dan ABI manifest |
| 19. Installer/GPT | `19-gpt-partition.[ch]` — validasi batas partisi dan overlap |
| 20. ISO/release | `20-release-manifest.[ch]` — validasi token versi/arsitektur dan hash nonkosong |

Pengujian lintas modul yang hanya menguji kontrak primitif:
- `pengujian/os/uji_20_komponen_native.c`
- `bash pengujian/os/uji_20_komponen_native.sh`
- CI: `.github/workflows/20-komponen-native.yml`

**Batas klaim:** ini membuktikan adanya fondasi kode dan tes unit kontrak, bukan komponen OS penuh. Belum ada klaim bahwa boot chain sudah meluncurkan kernel lewat kode baru ini, scheduler sudah menjadwalkan CPU nyata, PCI/USB/audio/network sudah menggerakkan hardware, filesystem sudah menyimpan data, installer sudah memasang OS, atau ISO sudah siap produksi. Implementasi produksi yang sudah ada di area repository lain tetap perlu audit dan pengujian regresi tersendiri.
