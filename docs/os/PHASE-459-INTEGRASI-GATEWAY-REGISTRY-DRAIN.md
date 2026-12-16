# Fase 459 — Integrasi gateway WebSocket dengan registry node

## Integrasi
`PengendaliGatewayNodeRealtime` menghubungkan registry Redis Fase 458 dengan pengarah koneksi Fase 457. Gunakan `pasangPengendaliGatewayNodeRealtime(konfigurasi, pengendali)` saat membuat `ServerWebSocketNUSANTARA`.

Setiap instance gateway wajib:
- mengirim heartbeat berkala lewat `kirimHeartbeat`;
- meneruskan perubahan pemantau kesehatan lewat `perbaruiKesehatan`;
- menggunakan `pemeriksaPenerimaanKoneksi` pada konfigurasi server agar handshake baru ditolak ketika node lokal tidak sehat, drain, atau lease kedaluwarsa;
- memilih tujuan koneksi baru melalui `pilihTujuanKoneksiBaru` pada load balancer/proxy.

## Operasi drain
`aturDrainOperator(true/false)` hanya mengubah flag drain manual. Pemulihan health hanya mengubah drain otomatis di registry. Endpoint operator yang memanggil metode ini wajib memiliki autentikasi dan otorisasi tersendiri.

## Keamanan dan batasan
Pemeriksaan admission fail-closed jika Redis gagal atau record node tidak tersedia. Ini tidak memindahkan socket yang sudah aktif dan tidak otomatis mengonfigurasi reverse proxy. Integrator harus memasang pemeriksa pada semua instance gateway dan menghubungkan pemilih tujuan ke load balancer. Uji integrasi Redis nyata dan failover tetap menjadi gerbang produksi.
