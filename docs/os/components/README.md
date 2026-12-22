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