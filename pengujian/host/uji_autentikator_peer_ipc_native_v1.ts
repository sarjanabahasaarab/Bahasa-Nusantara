import assert from 'node:assert/strict';
import { buatAutentikatorPeerIPCNativeV1 } from '../../src/host/autentikator-peer-ipc-native-v1';

let waktu=10_000;
let urutan=0;
let identitasAktif={idPeer:'peer-0001',subjek:'akun-lokal',sidikKredensial:'K'.repeat(43)};
let verifikasi=true;
let panggilanVerifikasi=0;
const auth=buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi:async()=>identitasAktif,
  buatNilaiAcak:async()=>{urutan++;return String(urutan).padStart(43,'A');},
  verifikasiBukti:async(x)=>{panggilanVerifikasi++;assert.equal(x.versiProtokol,1);assert.equal(x.nonce.length,43);return verifikasi;},
  sekarang:()=>waktu,
  masaBerlakuTantanganMs:2000,
  masaBerlakuSesiMs:60000,
});
const t=await auth.buatTantangan('connection-01');
assert.equal(t.berhasil,true);
if (!('tantangan' in t)) throw new Error('Tantangan tidak dibuat');
const sukses=await auth.autentikasi({idKoneksi:'connection-01',idTantangan:t.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(sukses.berhasil,true);
assert.equal((await auth.bacaSesiTepercaya('connection-01'))?.subjek,'akun-lokal');
const ulang=await auth.autentikasi({idKoneksi:'connection-01',idTantangan:t.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(ulang.berhasil,false);
assert.equal(panggilanVerifikasi,1);

const tSalah=await auth.buatTantangan('connection-02');
assert.equal(tSalah.berhasil,true);
if (!('tantangan' in tSalah)) throw new Error('Tantangan kedua gagal');
const lintasKoneksi=await auth.autentikasi({idKoneksi:'connection-03',idTantangan:tSalah.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(lintasKoneksi.berhasil,false);

const tIdentitas=await auth.buatTantangan('connection-04');
assert.equal(tIdentitas.berhasil,true);
if (!('tantangan' in tIdentitas)) throw new Error('Tantangan ketiga gagal');
identitasAktif={...identitasAktif,sidikKredensial:'Z'.repeat(43)};
const berubah=await auth.autentikasi({idKoneksi:'connection-04',idTantangan:tIdentitas.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(berubah.berhasil,false);
identitasAktif={idPeer:'peer-0001',subjek:'akun-lokal',sidikKredensial:'K'.repeat(43)};

const tKedaluwarsa=await auth.buatTantangan('connection-05');
assert.equal(tKedaluwarsa.berhasil,true);
if (!('tantangan' in tKedaluwarsa)) throw new Error('Tantangan keempat gagal');
waktu+=3000;
const expired=await auth.autentikasi({idKoneksi:'connection-05',idTantangan:tKedaluwarsa.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(expired.berhasil,false);

const tGagal=await auth.buatTantangan('connection-06');
assert.equal(tGagal.berhasil,true);
if (!('tantangan' in tGagal)) throw new Error('Tantangan kelima gagal');
verifikasi=false;
const ditolak=await auth.autentikasi({idKoneksi:'connection-06',idTantangan:tGagal.tantangan.idTantangan,bukti:'B'.repeat(64)});
assert.equal(ditolak.berhasil,false);
verifikasi=true;

const tPutus=await auth.buatTantangan('connection-07');
assert.equal(tPutus.berhasil,true);
if (!('tantangan' in tPutus)) throw new Error('Tantangan keenam gagal');
auth.putuskan('connection-01');
assert.equal(await auth.bacaSesiTepercaya('connection-01'),null);
auth.putuskan('connection-07');
assert.equal(auth.statistik().sesiAktif,0);

const authRusak = buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi: async () => { throw new Error('OS credential provider unavailable'); },
  buatNilaiAcak: async () => 'R'.repeat(43),
  verifikasiBukti: async () => true,
});
const providerGagal = await authRusak.buatTantangan('connection-08');
assert.equal(providerGagal.berhasil, false);
console.log('Fase 518: identitas peer, bukti kriptografis terinjeksi, anti-replay, binding koneksi, expiry, revoke lulus.');
