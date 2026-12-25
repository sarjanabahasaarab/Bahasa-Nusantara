# Komponen 12 — Jaringan

## Implementasi parser dan TCP lifecycle primitive

- `src/runtime/os/network/ipv4.h` dan `ipv4.c`: parser Ethernet II, satu tag VLAN 802.1Q, IPv4 dengan checksum, UDP dengan pseudo-header checksum, serta parser TCP dengan pseudo-header checksum.
- `nus_net_parse_tcp`: memvalidasi protokol IPv4, menolak fragmen yang belum direassembly, memeriksa panjang minimum dan data offset TCP, menolak reserved bits, memverifikasi checksum TCP wajib, lalu mengembalikan port, sequence/acknowledgment, flags, window, urgent pointer, dan payload.
- `src/runtime/os/network/tcp-state.[ch]`: state transition primitive untuk CLOSED, LISTEN, SYN-SENT, SYN-RECEIVED, ESTABLISHED, FIN-WAIT, CLOSE-WAIT, CLOSING, LAST-ACK, dan TIME-WAIT; memvalidasi local open/close/timeout serta control flags SYN/ACK/FIN/RST.
- `pengujian/os/uji_network_tcp_native.c`: parser TCP segment valid, field parsing, header terpotong, data offset/reserved bits invalid, checksum rusak, protokol salah, dan fragmen.
- `pengujian/os/uji_network_tcp_state_native.c`: lifecycle transitions, simultaneous open, graceful close, reset, timeout, dan invalid transitions.

## Batas keamanan dan cakupan

State machine ini hanya primitive transisi state. Ia belum memvalidasi sequence/acknowledgment windows, mengelola retransmission, congestion/flow control, timer TIME-WAIT, socket API, packet emission, atau menerima koneksi melalui NIC. Reassembly IP, driver Ethernet/Wi-Fi, DHCP, DNS, routing, dan firewall juga belum diklaim selesai.

## Verifikasi

Jalankan:
- `bash pengujian/os/uji_network_tcp_native.sh`
- `bash pengujian/os/uji_network_tcp_state_native.sh`

Tes membuktikan kontrak parser dan state transition host-testable, bukan jaringan end-to-end.
