# Fase 452 — Integrasi autentikasi dan CSRF API perangkat

## Tujuan
Menyediakan adaptor siap-pasang antara autentikasi aplikasi dan endpoint pengelolaan perangkat Fase 450/451.

## Integrasi
Gunakan `buatPemeriksaSesiPerangkat` dari `src/web/pemeriksaSesiPerangkat.ts`, lalu teruskan hasilnya sebagai `identifikasiSesi` pada `daftarkanRuteKeamananPerangkat`.

```ts
const identifikasiSesi = buatPemeriksaSesiPerangkat({
  ambilSesiTerverifikasi: req => layananAutentikasi.ambilSesiTerverifikasi(req),
  asalDiizinkan: ['https://akun.contoh.id'],
});
daftarkanRuteKeamananPerangkat(app.router, { pengelola, identifikasiSesi });
```

`ambilSesiTerverifikasi` harus mengembalikan identitas sesi dari penyimpanan/sistem autentikasi server yang otoritatif. Jangan mengambil ID pengguna atau sesi dari body, query, maupun header buatan klien.

## Perlindungan mutasi
- GET/HEAD/OPTIONS tetap membutuhkan sesi server yang sah.
- POST/DELETE memerlukan Origin yang sama persis dengan salah satu `asalDiizinkan`.
- POST/DELETE memerlukan token cookie `nusantara_csrf` dan header `x-csrf-token` yang identik; perbandingan memakai verifikator CSRF dengan perbandingan waktu konstan.
- Origin yang hilang/asing, token hilang/tidak cocok, dan kegagalan resolver ditolak (gagal tertutup).

## Batas integrasi
Adaptor ini tidak menciptakan sistem login, cookie sesi, atau penyimpanan sesi produksi. Aplikasi wajib memasang resolver autentikasi yang sudah ada, mengatur cookie CSRF pada proses penerbitan token, serta mengonfigurasi origin HTTPS produksi yang tepat. Pengujian fase ini menguji kontrak adaptor; bukan sertifikasi deployment produksi.

## Pengujian
`npm run test:device-session-auth-v452`
