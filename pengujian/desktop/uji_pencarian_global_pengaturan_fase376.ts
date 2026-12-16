import { strict as assert } from 'node:assert';
import { cariModulPengaturanGlobal } from '../../src/desktop/settings/katalog-pengaturan';

const dns = cariModulPengaturanGlobal('DNS');
assert.ok(dns.length > 0, 'DNS harus ditemukan tanpa memilih kategori Jaringan terlebih dahulu.');
assert.ok(dns.some(hasil => hasil.modul.id === 'ip-dns' && hasil.kategoriId === 'jaringan'));

const antivirus = cariModulPengaturanGlobal('antivirus perlindungan');
assert.equal(antivirus.length, 1);
assert.equal(antivirus[0].modul.id, 'antivirus');
assert.equal(antivirus[0].kategoriNama, 'Keamanan & Privasi');

const driver = cariModulPengaturanGlobal('driver');
assert.ok(driver.some(hasil => hasil.modul.id === 'driver'));
assert.ok(driver.some(hasil => hasil.modul.id === 'pembaruan-driver-aplikasi'));

assert.deepEqual(cariModulPengaturanGlobal('   '), []);
assert.deepEqual(cariModulPengaturanGlobal('kata-yang-tidak-ada'), []);
assert.equal(cariModulPengaturanGlobal('DNS otomatis').some(hasil => hasil.modul.id === 'ip-dns'), true);

console.log('Fase 376 — pencarian global Pengaturan: LULUS');
