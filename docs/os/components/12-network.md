# Komponen 12 — Jaringan

## Implementasi parser native

- `src/runtime/os/network/ipv4.h` dan `ipv4.c`: parser Ethernet II, satu tag VLAN 802.1Q, IPv4 dengan checksum, UDP dengan pseudo-header checksum, serta parser TCP dengan pseudo-header checksum.
- `nus_net_parse_tcp`: memvalidasi protokol IPv4, menolak fragmen yang belum direassembly, memeriksa panjang minimum dan data offset TCP, menolak reserved bits, memverifikasi checksum TCP wajib, lalu mengembalikan port, sequence/acknowledgment, flags, window, urgent pointer, dan payload tanpa alokasi memori.
- `pengujian/os/uji_network_tcp_native.c`: uji segment TCP valid, field parsing, header terpotong, data offset/reserved bits invalid, checksum rusak, protokol salah, dan fragmen.
- `pengujian/os/uji_20_komponen_native.sh`: menjalankan dedicated test TCP dengan C11 dan warning ketat.

## Batas keamanan dan cakupan

Parser TCP hanya memvalidasi framing dan checksum sebuah segment unfragmented. Parser ini **bukan** TCP state machine: belum melakukan handshake, retransmission, congestion control, flow control, connection lifecycle, socket API, atau reassembly. Tidak ada driver Ethernet/Wi-Fi, DHCP, DNS, routing, firewall, atau konektivitas hardware yang diklaim.

Parser tidak mengalokasikan atau menyalin payload. Buffer input harus tetap hidup selama hasil parser digunakan.

## Verifikasi

Jalankan `bash pengujian/os/uji_20_komponen_native.sh`. Tes membuktikan kontrak parser host-testable, bukan jaringan end-to-end.
