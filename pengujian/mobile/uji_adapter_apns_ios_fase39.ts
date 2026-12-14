import { AdaptorIOSMobile } from '../../src/mobile/native/adapters/ios_adapter';
function pastikan(k: boolean, m: string): void { if (!k) throw new Error(m); }
async function main(): Promise<void> {
 const host = globalThis as typeof globalThis & { NusantaraPushBridge?: { daftarkan?: (id:string)=>void; hapusPendaftaran?: (id:string)=>void }; __nusantaraIOSPushResult?: (id:string,r:any)=>void };
 const oldBridge=host.NusantaraPushBridge, oldCallback=host.__nusantaraIOSPushResult;
 try {
  const adapter=new AdaptorIOSMobile();
  host.NusantaraPushBridge={daftarkan:(id)=>host.__nusantaraIOSPushResult?.(id,{sukses:true,provider:'apns',token:'apns-device-token-real-test'}),hapusPendaftaran:(id)=>host.__nusantaraIOSPushResult?.(id,{sukses:false,kodeGalat:'APNS_SERVER_REVOCATION_REQUIRED',pesan:'Server harus menonaktifkan token.'})};
  const ok=await adapter.daftarkanPush(); pastikan(Boolean(ok.sukses && ok.data?.provider === 'apns' && ok.data?.token === 'apns-device-token-real-test'),'Token APNs valid harus diteruskan.');
  host.NusantaraPushBridge.daftarkan=(id)=>host.__nusantaraIOSPushResult?.(id,{sukses:true,provider:'fcm',token:'wrong-provider'});
  const wrong=await adapter.daftarkanPush(); pastikan(!wrong.sukses && wrong.status==='kesalahan_konfigurasi','Adapter iOS harus menolak provider FCM.');
  host.NusantaraPushBridge.daftarkan=(id)=>host.__nusantaraIOSPushResult?.(id,{sukses:false,kodeGalat:'OPERASI_GAGAL',pesan:'izin ditolak'});
  const denied=await adapter.daftarkanPush(); pastikan(!denied.sukses,'Izin ditolak tidak boleh menjadi sukses.');
  const revoke=await adapter.hapusPendaftaranPush(); pastikan(Boolean(!revoke.sukses && revoke.pesan?.includes('Server')),'Pencabutan server APNs tidak boleh disamarkan sebagai sukses lokal.');
  delete host.NusantaraPushBridge; const missing=await adapter.daftarkanPush(); pastikan(!missing.sukses && missing.status==='tidak_didukung','Bridge hilang harus gagal tertutup.');
  console.log('[LULUS] 5 pemeriksaan adapter APNs iOS');
 } finally { if(oldBridge)host.NusantaraPushBridge=oldBridge;else delete host.NusantaraPushBridge;if(oldCallback)host.__nusantaraIOSPushResult=oldCallback;else delete host.__nusantaraIOSPushResult; }
}
main().catch(e=>{console.error(e);process.exitCode=1;});
