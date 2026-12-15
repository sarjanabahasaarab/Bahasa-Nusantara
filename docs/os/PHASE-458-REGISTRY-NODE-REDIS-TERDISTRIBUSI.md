# Fase 458 — Registry node realtime terdistribusi

## Cakupan
- Registry node bersama berbasis Redis dengan lease heartbeat dan pembersihan node kedaluwarsa.
- Pembaruan heartbeat mempertahankan metadata drain manual dan otomatis.
- Status kesehatan lintas node disimpan pada record yang sama.
- Drain operator dipisahkan dari drain kesehatan.

## API
Gunakan PenyimpanRegistryNodeRealtimeRedis dengan klien node-redis v4/v5 yang menyediakan eval(script, { keys, arguments }). Panggil perbaruiHeartbeat berkala, perbaruiKesehatan dari pemantau node, aturDrainManual dari kontrol operator, dan ambilSemua sebagai sumber PengarahKoneksiNodeRealtime.

## Konsistensi dan keselamatan
- Mutasi satu node dilakukan dalam satu skrip Lua agar penggabungan field atomik.
- Kunci data dan lease memakai hash-tag Redis Cluster yang sama.
- Kesehatan pulih hanya menghapus drain otomatis; drain manual tetap berlaku sampai operator membatalkannya.
- Node yang lease-nya kedaluwarsa dibuang saat pembacaan.
- Batasi akses Redis dengan ACL/TLS dan jaringan privat; autentikasi antar-node tetap wajib.

## Batasan
Ini menyediakan adapter dan kontrak penyimpanan, bukan bootstrap server. Integrasi heartbeat aktual, otorisasi endpoint operator, invalidasi cache, dan uji failover Redis Cluster nyata tetap diperlukan sebelum produksi.
