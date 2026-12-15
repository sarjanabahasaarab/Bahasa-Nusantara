import assert from 'node:assert/strict';
import { buatMesinPaketNASHost } from '../../src/paket/nas-host-runtime';

const mesin = buatMesinPaketNASHost({
  direktoriAplikasi: '/var/lib/nusantara/apps',
  lokasiTrustStore: '/var/lib/nusantara/trust/nas.json',
  pilihBerkasNative: async () => null,
  targetHost: 'pc-x86_64',
  abiHost: 'nusantara-elf64-v1',
});
assert.equal(typeof mesin.pilihPaketNAS, 'function');
assert.equal(typeof mesin.periksaPaketNAS, 'function');
assert.equal(typeof mesin.pasangPaketNAS, 'function');
assert.equal(typeof mesin.daftarAplikasiNAS, 'function');
assert.equal(typeof mesin.hapusPaketNAS, 'function');
assert.equal(await mesin.pilihPaketNAS(), null);
console.log('Fase 341: adaptor mesin NAS host — 6 pemeriksaan kontrak lulus.');
