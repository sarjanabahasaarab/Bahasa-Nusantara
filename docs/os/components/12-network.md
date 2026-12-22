# Komponen 12 — Jaringan

## Implementasi mandiri tahap awal
- `src/runtime/os/network/ipv4.h` dan `ipv4.c`: parser Ethernet II, satu tag VLAN 802.1Q, IPv4 dengan pemeriksaan checksum, dan UDP dengan pemeriksaan pseudo-header checksum.
- `pengujian/os/uji_network_ipv4_native.c`: uji batas frame, VLAN, header IPv4, checksum, UDP, serta fragmen yang belum didukung.
- `pengujian/os/uji_network_ipv4_native.sh`: kompilasi host C11 dengan peringatan sebagai error dan menjalankan tes.
- Modul ini sengaja belum didaftarkan ke driver, socket, pengaturan jaringan, atau layanan lain. Belum ada driver Ethernet/Wi-Fi, DHCP, DNS, TCP, firewall, atau konektivitas perangkat keras yang diklaim.

## Batas keamanan dan cakupan
Parser tidak mengalokasikan memori, tidak menyalin payload, tidak mengakses perangkat keras, dan menolak paket terfragmentasi pada jalur UDP sampai reassembly tersedia. Buffer masukan harus tetap hidup selama hasil parser digunakan.

## Verifikasi
Jalankan `bash pengujian/os/uji_network_ipv4_native.sh`. Pengujian ini hanya membuktikan parser dan validasi paket; bukan koneksi jaringan end-to-end.
