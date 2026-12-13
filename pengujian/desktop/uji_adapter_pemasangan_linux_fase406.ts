import { strict as assert } from 'node:assert';
import { buatRencanaPratinjauLinux } from '../../src/desktop/settings/adapter-pemasangan-linux';
import type { ManifestPaketTerpadu } from '../../src/desktop/settings/mesin-pemasangan-terpadu';

const dasar: ManifestPaketTerpadu = {
 id:'org.contoh.aplikasi', nama:'Contoh', platformAsal:'linux', format:'deb',
 platformTarget:'linux', ukuranByte:2048, sha256:'b'.repeat(64), sumber:'repositori',
};
const deb=buatRencanaPratinjauLinux(dasar);
assert.equal(deb.berhasil,true);
assert.equal(deb.executable,'/usr/bin/apt-get');
assert.deepEqual(deb.argv,['--simulate','install','--','org.contoh.aplikasi']);
assert.equal(deb.dapatDieksekusi,false);
assert.equal(deb.mode,'pratinjau-saja');
const rpm=buatRencanaPratinjauLinux({...dasar,format:'rpm',id:'contoh'});
assert.equal(rpm.executable,'/usr/bin/dnf');
assert.deepEqual(rpm.argv,['install','--assumeno','--','contoh']);
assert.equal(rpm.dapatDieksekusi,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,id:'contoh; rm -rf /'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,platformAsal:'windows'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,platformTarget:'windows'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,format:'flatpak'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,format:'snap'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,format:'appimage'}).berhasil,false);
assert.equal(buatRencanaPratinjauLinux({...dasar,format:'exe'}).berhasil,false);
console.log('Fase 406 — adapter pratinjau pemasangan Linux: LULUS (12 pemeriksaan).');
