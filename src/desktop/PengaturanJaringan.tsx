import React,{useCallback,useEffect,useState} from 'react';
import {Bluetooth,Globe,RefreshCw,Router,Wifi,WifiOff} from 'lucide-react';
import {normalisasiStatusJaringan,type StatusJaringan} from './settings/status-jaringan';
type Kunci='wifi'|'bluetooth';
export default function PengaturanJaringan(){
 const [data,setData]=useState<StatusJaringan>();
 const [status,setStatus]=useState<'memuat'|'tersedia'|'tidak-tersedia'|'gagal'>('memuat');
 const [sibuk,setSibuk]=useState<Kunci|null>(null);
 const [pesan,setPesan]=useState('');
 const host=typeof window!=='undefined'?window.nusantaraNative?.jaringan:undefined;
 const muat=useCallback(async():Promise<StatusJaringan|undefined>=>{
  if(!host){setData(undefined);setStatus('tidak-tersedia');return undefined;}
  setStatus('memuat');
  try{
   const hasil=normalisasiStatusJaringan(await host.bacaStatus());
   setData(hasil);setStatus(hasil?'tersedia':'gagal');
   return hasil;
  }catch{setData(undefined);setStatus('gagal');return undefined;}
 },[host]);
 useEffect(()=>{void muat();},[muat]);
 const ubah=async(kunci:Kunci,aktif:boolean)=>{
  if(!host?.atur){setPesan('Host native belum menyediakan kontrol untuk fitur ini.');return;}
  setSibuk(kunci);setPesan('');
  try{
   const berhasil=await host.atur(kunci,aktif);
   if(berhasil!==true){setPesan('Host native tidak mengonfirmasi perubahan.');return;}
   const hasilBaca=await muat();
   const nilaiTerverifikasi=kunci==='wifi'?hasilBaca?.wifiAktif:hasilBaca?.bluetoothAktif;
   if(nilaiTerverifikasi!==aktif){
    setPesan('Perintah diterima, tetapi status akhir belum cocok atau belum dapat diverifikasi. Periksa perangkat sebelum mencoba lagi.');
    return;
   }
   setPesan(aktif?'Perubahan berhasil dan status Aktif sudah diverifikasi.':'Perubahan berhasil dan status Nonaktif sudah diverifikasi.');
  }catch{setPesan('Perubahan gagal. Periksa layanan jaringan perangkat.');}
  finally{setSibuk(null);}
 };
 const sakelar=(label:string,kunci:Kunci,aktif?:boolean)=> <div className="nsp-network-toggle"><div><b>{label}</b><small>{aktif===undefined?'Status belum dilaporkan':aktif?'Aktif':'Nonaktif'}</small></div><button type="button" disabled={aktif===undefined||!host?.atur||sibuk!==null} aria-pressed={aktif===true} onClick={()=>void ubah(kunci,!aktif)}>{sibuk===kunci?'Memproses…':aktif?'Matikan':'Aktifkan'}</button></div>;
 return <article className="nsp-network-panel">
  <header><div><small>PUSAT KONEKTIVITAS</small><h3>Jaringan dan Internet</h3><p>Kelola koneksi melalui layanan jaringan native NUSANTARA.</p></div><button type="button" onClick={()=>void muat()}><RefreshCw size={14}/> Perbarui</button></header>
  <div className={'nsp-network-status '+(status==='tersedia'?'ready':'')} role="status">{status==='tersedia'?'Status dibaca dari host native.':status==='memuat'?'Membaca status jaringan…':status==='gagal'?'Host mengirim status yang tidak valid.':'Layanan jaringan native belum tersedia; kontrol perangkat dinonaktifkan.'}</div>
  <section><h4><Wifi size={16}/> Koneksi nirkabel</h4>
   {sakelar('Wi-Fi','wifi',data?.wifiAktif)}
   <div className="nsp-network-info"><span>Jaringan Wi-Fi</span><b>{data?.namaWifi??'Tidak dilaporkan'}</b></div>
   {sakelar('Bluetooth','bluetooth',data?.bluetoothAktif)}
   <div className="nsp-network-info"><span>Perangkat Bluetooth</span><b>{data?.jumlahPerangkatBluetooth===undefined?'Tidak dilaporkan':data.jumlahPerangkatBluetooth.toLocaleString('id-ID')}</b></div>
  </section>
  <section><h4><Router size={16}/> Ethernet dan internet</h4>
   <div className="nsp-network-info"><span>Ethernet</span><b>{data?.ethernetTerhubung===undefined?'Tidak dilaporkan':data.ethernetTerhubung?'Terhubung':'Tidak terhubung'}</b></div>
   <div className="nsp-network-info"><span>Internet</span><b>{data?.internetTerhubung===undefined?'Tidak dilaporkan':data.internetTerhubung?'Terhubung':'Tidak terhubung'}</b></div>
   <div className="nsp-network-info"><span>Alamat IP</span><b>{data?.alamatIp??'Tidak dilaporkan'}</b></div>
   <div className="nsp-network-info"><span>Gateway</span><b>{data?.gateway??'Tidak dilaporkan'}</b></div>
   <div className="nsp-network-info"><span>DNS</span><b>{data?.dns?.join(', ')??'Tidak dilaporkan'}</b></div>
  </section>
  {pesan&&<p className="nsp-network-message" role="status">{pesan}</p>}
  <p className="nsp-network-foot"><Globe size={14}/> Pemindaian jaringan, pemilihan jaringan Wi-Fi, pengaturan IP/DNS, VPN, dan hotspot akan diaktifkan setelah API host native terkait tersedia.</p>
 </article>;
}
