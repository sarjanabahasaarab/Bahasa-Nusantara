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

// Fase 530: reservasi kapasitas harus berlaku juga saat beberapa permintaan paralel.
let lepasIdentitas!: () => void;
let identitasDipanggil!: () => void;
const menungguIdentitas = new Promise<void>(resolve => { identitasDipanggil = resolve; });
const gerbangIdentitas = new Promise<void>(resolve => { lepasIdentitas = resolve; });
let acakKapasitas = 0;
const authKapasitas = buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi: async () => {
    identitasDipanggil();
    await gerbangIdentitas;
    return { idPeer:'peer-cap01', subjek:'akun-lokal', sidikKredensial:'C'.repeat(43) };
  },
  buatNilaiAcak: async () => String(++acakKapasitas).padStart(43,'C'),
  verifikasiBukti: async () => true,
  jumlahTantanganMaksimum: 1,
});
const permintaanPertama = authKapasitas.buatTantangan('connection-cap');
await menungguIdentitas;
const permintaanKedua = await authKapasitas.buatTantangan('connection-cap2');
assert.equal(permintaanKedua.berhasil, false);
lepasIdentitas();
assert.equal((await permintaanPertama).berhasil, true);

// Putuskan selama verifikasi tidak boleh menghasilkan sesi baru.
let mulaiVerifikasi!: () => void;
let lanjutVerifikasi!: () => void;
const verifikasiDimulai = new Promise<void>(resolve => { mulaiVerifikasi = resolve; });
const verifikasiDitahan = new Promise<void>(resolve => { lanjutVerifikasi = resolve; });
let acakPutus = 0;
const authPutus = buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi: async () => ({
    idPeer:'peer-cut01', subjek:'akun-lokal', sidikKredensial:'D'.repeat(43),
  }),
  buatNilaiAcak: async () => String(++acakPutus).padStart(43,'D'),
  verifikasiBukti: async () => {
    mulaiVerifikasi();
    await verifikasiDitahan;
    return true;
  },
});
const tantanganPutus = await authPutus.buatTantangan('connection-cut');
assert.equal(tantanganPutus.berhasil, true);
if (!('tantangan' in tantanganPutus)) throw new Error('Tantangan putus gagal dibuat');
const autentikasiTertahan = authPutus.autentikasi({
  idKoneksi:'connection-cut', idTantangan:tantanganPutus.tantangan.idTantangan, bukti:'D'.repeat(64),
});
await verifikasiDimulai;
authPutus.putuskan('connection-cut');
lanjutVerifikasi();
assert.equal((await autentikasiTertahan).berhasil, false);
assert.equal(await authPutus.bacaSesiTepercaya('connection-cut'), null);

// Provider CSPRNG yang melempar exception harus menghasilkan kegagalan tertutup.
const authAcakGagal = buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi: async () => ({
    idPeer:'peer-rand1', subjek:'akun-lokal', sidikKredensial:'E'.repeat(43),
  }),
  buatNilaiAcak: async () => { throw new Error('CSPRNG unavailable'); },
  verifikasiBukti: async () => true,
});
const acakGagal = await authAcakGagal.buatTantangan('connection-rand');
assert.equal(acakGagal.berhasil, false);

// putuskan saat pembacaan ulang identitas berlangsung tidak boleh mengembalikan sesi usang.
let tahanBaca = false;
let mulaiBaca!: () => void;
let lanjutBaca!: () => void;
const bacaDimulai = new Promise<void>(resolve => { mulaiBaca = resolve; });
const bacaDitahan = new Promise<void>(resolve => { lanjutBaca = resolve; });
let acakBaca = 0;
const authBaca = buatAutentikatorPeerIPCNativeV1({
  bacaIdentitasPeerTerautentikasi: async () => {
    if (tahanBaca) { mulaiBaca(); await bacaDitahan; }
    return { idPeer:'peer-read1', subjek:'akun-lokal', sidikKredensial:'F'.repeat(43) };
  },
  buatNilaiAcak: async () => String(++acakBaca).padStart(43,'F'),
  verifikasiBukti: async () => true,
});
const tantanganBaca = await authBaca.buatTantangan('connection-read');
assert.equal(tantanganBaca.berhasil, true);
if (!('tantangan' in tantanganBaca)) throw new Error('Tantangan baca gagal dibuat');
const sesiBaca = await authBaca.autentikasi({
  idKoneksi:'connection-read', idTantangan:tantanganBaca.tantangan.idTantangan, bukti:'F'.repeat(64),
});
assert.equal(sesiBaca.berhasil, true);
tahanBaca = true;
const pembacaanTertahan = authBaca.bacaSesiTepercaya('connection-read');
await bacaDimulai;
authBaca.putuskan('connection-read');
lanjutBaca();
assert.equal(await pembacaanTertahan, null);
console.log('Fase 530: reservasi kapasitas paralel, pembatalan saat disconnect, kegagalan CSPRNG, dan revokasi saat readback lulus.');

