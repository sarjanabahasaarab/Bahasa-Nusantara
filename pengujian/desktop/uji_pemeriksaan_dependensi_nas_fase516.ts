import assert from 'node:assert/strict';
import { periksaDependensiPaketNASDesktop, dependensiMasihSama, type HasilPemeriksaanDependensiNAS } from '../../src/desktop/settings/layanan-dependensi-nas';
import { pasangPaketNASDesktop } from '../../src/desktop/settings/layanan-operasi-nas';
type Lingkungan = { window?: unknown };
const env = globalThis as unknown as Lingkungan;
const lama = env.window;
const token = 'previewToken_123456';
const baik = { berhasil:true, pesan:'OK', daftar:[{id:'nusantara.core',versiDiminta:'^1.2.0',versiTerpasang:'1.3.0',status:'terpenuhi'}], konflik:[], siklus:[] };
async function utama() {
  try {
    Reflect.deleteProperty(env,'window');
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'SSR harus ditolak');
    env.window={nusantaraNative:{versiApi:1,nas:{}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'Host tanpa pemeriksa ditolak');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>baik}}};
    const siap=await periksaDependensiPaketNASDesktop(token);
    assert.equal(siap.dapatDipasang,true);
    for (const status of ['hilang','tidak-kompatibel','konflik']) {
      env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({...baik,daftar:[{...baik.daftar[0],status}]})}}};
      assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,status+' harus mengunci');
    }
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({...baik,konflik:['versi bentrok']})}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'Konflik mengunci');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({...baik,siklus:['a -> b -> a']})}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'Siklus mengunci');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({...baik,daftar:[{...baik.daftar[0],id:'../../etc/passwd'}]})}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'ID traversal ditolak');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({...baik,daftar:[...baik.daftar,...baik.daftar]})}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'ID duplikat ditolak');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>({berhasil:true,pesan:'OK',daftar:[],konflik:[],siklus:[]})}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,true,'Paket tanpa dependensi dapat lolos');
    assert.equal((await periksaDependensiPaketNASDesktop('token')).dapatDipasang,false,'Token pendek ditolak');
    env.window={nusantaraNative:{versiApi:1,nas:{periksaDependensi:async()=>{throw new Error('host down')}}}};
    assert.equal((await periksaDependensiPaketNASDesktop(token)).dapatDipasang,false,'Kegagalan host ditolak');
    const snapshot: HasilPemeriksaanDependensiNAS = {berhasil:true,dapatDipasang:true,pesan:'OK',daftar:[{id:'nusantara.core',versiDiminta:'^1.2.0',versiTerpasang:'1.3.0',status:'terpenuhi'}],konflik:[],siklus:[]};
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,daftar:[...snapshot.daftar]}),true,'Snapshot sama diterima');
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,daftar:[{...snapshot.daftar[0],versiTerpasang:'2.0.0'}]}),false,'Perubahan versi terpasang ditolak');
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,daftar:[{...snapshot.daftar[0],status:'konflik'}],dapatDipasang:false}),false,'Perubahan status ditolak');
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,daftar:[]}),false,'Dependensi hilang ditolak');
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,konflik:['bentrok'],dapatDipasang:false}),false,'Konflik baru ditolak');
    assert.equal(dependensiMasihSama(snapshot,{...snapshot,siklus:['a -> b -> a'],dapatDipasang:false}),false,'Siklus baru ditolak');
    const banyak: HasilPemeriksaanDependensiNAS = {...snapshot,daftar:[...snapshot.daftar,{id:'nusantara.ui',versiDiminta:'^2',versiTerpasang:'2.1',status:'terpenuhi'}]};
    const banyakTerurut: HasilPemeriksaanDependensiNAS = {...banyak,daftar:[...banyak.daftar].reverse()};
    assert.equal(dependensiMasihSama(banyak,banyakTerurut),true,'Urutan host tidak memengaruhi snapshot');
    const kemampuan = {
      pemilihBerkasNative:true, otorisasiAdministrator:true, auditPersisten:true,
      direktoriTerlindungi:true, trustStoreTerlindungi:true, verifikasiDependensi:true,
      jurnalTransaksi:true, pemulihanOtomatis:true, isolasiPaket:true,
      validasiDependensiSaatCommit:true,
    };
    let inputCommit: unknown;
    env.window={nusantaraNative:{
      versiApi:1,
      status:async()=>({api:1,tersedia:true,kemampuan,alasan:[]}),
      nas:{
        pratinjauPemasangan:async()=>({}),
        periksaDependensi:async()=>baik,
        pasangDenganValidasiDependensi:async(input:unknown)=>{inputCommit=input;return {berhasil:true,pesan:'Commit tervalidasi'};},
        hapus:async()=>({berhasil:true,pesan:'OK'}),
      },
    }};
    const dependensiDiharapkan=[{id:'nusantara.core',versiDiminta:'^1.2.0',versiTerpasang:'1.3.0',status:'terpenuhi' as const}];
    const commit=await pasangPaketNASDesktop(token,[],dependensiDiharapkan);
    assert.equal(commit.berhasil,true,'Host dengan kontrak commit atomik dapat dipanggil');
    assert.deepEqual(inputCommit,{idPratinjau:token,izinDisetujui:[],dependensiDiharapkan},'Snapshot dependensi wajib dikirim ke host commit');
    env.window={nusantaraNative:{
      versiApi:1,status:async()=>({api:1,tersedia:true,kemampuan,alasan:[]}),
      nas:{pratinjauPemasangan:async()=>({}),periksaDependensi:async()=>baik,
        pasang:async()=>({berhasil:true,pesan:'legacy'}),hapus:async()=>({berhasil:true,pesan:'OK'})},
    }};
    assert.equal((await pasangPaketNASDesktop(token,[],dependensiDiharapkan)).berhasil,false,'API pemasangan lama tanpa validasi atomik ditolak');
    console.log('Fase 516–518 — pemeriksaan dependensi dan kontrak commit NAS: LULUS (21 skenario).');
  } finally {
    if (lama===undefined) Reflect.deleteProperty(env,'window'); else env.window=lama;
  }
}
void utama();
