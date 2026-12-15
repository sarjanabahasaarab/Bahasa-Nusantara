import assert from 'node:assert/strict';
import {bacaKesiapanHostNASDesktop} from '../../src/desktop/settings/layanan-operasi-nas';
type Lingkungan={window?:unknown};const env=globalThis as unknown as Lingkungan;const lama=env.window;
const fungsiNAS={pratinjauPemasangan:async()=>({}),periksaDependensi:async()=>({}),pasangDenganValidasiDependensi:async()=>({}),hapus:async()=>({})};
const kontrol={pemilihBerkasNative:true,otorisasiAdministrator:true,auditPersisten:true,direktoriTerlindungi:true,trustStoreTerlindungi:true,verifikasiDependensi:true,jurnalTransaksi:true,pemulihanOtomatis:true,isolasiPaket:true,validasiDependensiSaatCommit:true};
async function utama(){
 try{
  env.window={nusantaraNative:{versiApi:1,nas:fungsiNAS,status:async()=>({tersedia:true,api:1,kemampuan:kontrol,alasan:[]})}};
  const siap=await bacaKesiapanHostNASDesktop();assert.equal(siap.tersedia,true);
  for(const k of Object.keys(kontrol) as Array<keyof typeof kontrol>){
   env.window={nusantaraNative:{versiApi:1,nas:fungsiNAS,status:async()=>({tersedia:true,api:1,kemampuan:{...kontrol,[k]:false},alasan:[]})}};
   const hasil=await bacaKesiapanHostNASDesktop();assert.equal(hasil.tersedia,false,k+' wajib mengunci pemasangan');
   assert.ok(hasil.alasan.some(x=>x.includes(k)));
  }
  const {jurnalTransaksi:_,...tanpaJurnal}=kontrol;
  env.window={nusantaraNative:{versiApi:1,nas:fungsiNAS,status:async()=>({tersedia:true,api:1,kemampuan:tanpaJurnal,alasan:[]})}};
  assert.equal((await bacaKesiapanHostNASDesktop()).tersedia,false,'Kontrak lama tanpa jurnal ditolak');
  env.window={nusantaraNative:{versiApi:1,nas:fungsiNAS,status:async()=>({tersedia:true,api:1,kemampuan:kontrol,alasan:[]})}};
  const hasil=await bacaKesiapanHostNASDesktop();assert.match(hasil.pesan,/dependensi.*jurnal.*pemulihan.*isolasi/i);
  console.log('Fase 515 — gerbang transaksi NAS: LULUS (12 skenario).');
 }finally{if(lama===undefined)Reflect.deleteProperty(env,'window');else env.window=lama;}
}
void utama();
