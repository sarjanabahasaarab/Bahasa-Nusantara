# Fase 453 — Integrasi sesi autentikasi pusat dan perangkat

## Tujuan
Menghubungkan manajemen perangkat Fase 449–452 dengan penyimpanan sesi autentikasi utama, sehingga pencabutan perangkat benar-benar menghapus sesi login pusat.

## Integrasi
Gunakan `buatAdaptorSesiAutentikasiPerangkat` dari `src/autentikasi/adaptorPerangkat.ts`:

```ts
const adaptor = buatAdaptorSesiAutentikasiPerangkat(layananAutentikasi);
const pengelola = new PengelolaPerangkatSesiWebSocket({
  penyimpan,
  cabutSesi: adaptor.cabutSesi,
  putusSesi: idSesi => hubWebSocket.putusSesi(idSesi),
});
daftarkanRuteKeamananPerangkat(router, {
  pengelola,
  identifikasiSesi: async req => adaptor.ambilSesiTerverifikasi(req),
});
```

Resolver memakai `LayananAutentikasi.validasiPermintaan`, sehingga token cookie/Bearer divalidasi oleh sesi pusat. ID pengguna numerik dan ID sesi internal dipetakan ke identitas perangkat.

## Pencabutan
`PengelolaSesi.hapusSesiBerdasarkanId` menghapus baris sesi dengan ID internal. ID wajib berupa 32 digit heksadesimal; token mentah tidak diterima. Pengelola perangkat hanya menghapus catatan perangkat setelah callback pencabutan berhasil. Callback `putusSesi` tetap harus dihubungkan ke hub WebSocket aktif agar koneksi realtime segera terputus; penghapusan sesi pusat tetap menjadi otoritas autentikasi.

## Batas integrasi produksi
Fase ini menyediakan adaptor konkret, bukan otomatis memasang rute atau hub pada bootstrap aplikasi. Aplikasi produksi tetap harus memasang adaptor pada bootstrap yang benar, memakai penyimpanan sesi bersama untuk semua instance, dan menghubungkan callback pemutusan WebSocket. Jangan menganggap pencabutan realtime lintas node tersertifikasi hanya dari uji unit adaptor.

## Pengujian
`npm run test:device-auth-session-bridge-v453`
