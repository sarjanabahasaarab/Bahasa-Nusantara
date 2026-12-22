import { strict as assert } from 'node:assert';
import {
  KATALOG_PENGATURAN,
  cariModulPengaturan,
  hitungCakupanPengaturan,
} from '../../src/desktop/settings/katalog-pengaturan';

const ringkasan = hitungCakupanPengaturan();
assert.equal(ringkasan.kategori, 15);
assert.ok(ringkasan.modul >= 30);
assert.equal(ringkasan.modul, ringkasan.bertahap + ringkasan.direncanakan);

const ids = KATALOG_PENGATURAN.flatMap(k => k.modul.map(m => m.id));
assert.equal(new Set(ids).size, ids.length, 'ID modul harus unik.');
assert.ok(KATALOG_PENGATURAN.every(k => k.nama && k.ringkasan && k.ikon && k.modul.length > 0));

for (const id of [
  'aplikasi-terpasang', 'pasang-hapus-aplikasi', 'driver', 'toolbox-sistem',
  'ip-dns', 'antivirus', 'firewall', 'host-security', 'layanan',
  'pembaruan-os', 'pemulihan-sistem', 'disk-partisi',
]) {
  assert.ok(cariModulPengaturan(id), `Modul penting ${id} harus terdaftar di Pengaturan.`);
}
assert.equal(cariModulPengaturan('modul-tidak-ada'), undefined);
assert.equal(cariModulPengaturan('antivirus')?.statusAwal, 'direncanakan');

for (const id of ['aplikasi-terpasang', 'inventaris-perangkat', 'layanan']) {
  assert.equal(
    cariModulPengaturan(id)?.statusAwal,
    'bertahap',
    `Modul ${id} memiliki panel baca/inventaris yang sudah tersedia dan harus berstatus bertahap.`,
  );
}

console.log(`Fase 336 — katalog pusat Pengaturan: LULUS (${ringkasan.kategori} kategori, ${ringkasan.modul} modul)`);
