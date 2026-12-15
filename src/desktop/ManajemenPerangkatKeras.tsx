import React,{useCallback,useEffect,useState} from 'react';
import {Cpu,HardDrive,Monitor,RefreshCw,Usb,Wifi} from 'lucide-react';
import {normalisasiInventarisPerangkat,type PerangkatKeras} from './settings/inventaris-perangkat';
const ikon=(kategori:string)=>{
 const k=kategori.toLocaleLowerCase('id-ID');
 if(k.includes('grafis')||k.includes('layar')) return <Monitor size={18}/>;
 if(k.includes('penyimpanan')||k.includes('disk')) return <HardDrive size={18}/>;
 if(k.includes('jaringan')||k.includes('wifi')) return <Wifi size={18}/>;
 if(k.includes('usb')||k.includes('periferal')) return <Usb size={18}/>;
 return <Cpu size={18}/>;
};
export default function ManajemenPerangkatKeras(){
 const [daftar,setDaftar]=useState<PerangkatKeras[]>([]);
 const [status,setStatus]=useState<'memuat'|'tersedia'|'kosong'|'tidak-tersedia'|'gagal'>('memuat');
 const [memuat,setMemuat]=useState(false);
 const muat=useCallback(async()=>{
  const host=typeof window!=='undefined'?window.nusantaraNative?.perangkat:undefined;
  if(!host||typeof host.bacaInventaris!=='function'){setDaftar([]);setStatus('tidak-tersedia');return;}
  setMemuat(true);setStatus('memuat');
  try{const hasil=normalisasiInventarisPerangkat(await host.bacaInventaris());if(!hasil){setDaftar([]);setStatus('gagal');}else{setDaftar(hasil);setStatus(hasil.length?'tersedia':'kosong');}}
  catch{setDaftar([]);setStatus('gagal');}
  finally{setMemuat(false);}
 },[]);
 useEffect(()=>{void muat();},[muat]);
 const label=status==='tersedia'?'Inventaris dibaca dari host native.':status==='kosong'?'Host native melaporkan belum ada perangkat dalam inventaris.':status==='memuat'?'Membaca perangkat keras…':status==='gagal'?'Respons inventaris perangkat tidak valid atau gagal dibaca.':'Host native belum menyediakan inventaris perangkat keras.';
 return <article className="nsp-hardware-panel">
  <header><div><small>MANAJEMEN PERANGKAT</small><h3>Perangkat Keras</h3><p>Inventaris perangkat internal dan eksternal yang terdeteksi sistem.</p></div><button type="button" onClick={()=>void muat()} disabled={memuat}><RefreshCw size={14}/> {memuat?'Memuat…':'Perbarui'}</button></header>
  <div className={'nsp-hardware-status'+(status==='tersedia'?' ready':'')} role="status">{label}</div>
  {status==='tersedia'&&<><b>{daftar.length.toLocaleString('id-ID')} perangkat terdeteksi</b><div className="nsp-hardware-list">{daftar.map(item=><section className="nsp-hardware-item" key={item.id}><span>{ikon(item.kategori)} {item.kategori}</span><b>{item.nama}</b><small>ID: {item.id}</small>{item.produsen&&<small>Produsen: {item.produsen}</small>}{item.model&&<small>Model: {item.model}</small>}{item.status&&<small>Status: {item.status}</small>}{item.driver&&<small>Driver: {item.driver}</small>}</section>)}</div></>}
  <p className="nsp-hardware-foot">Data hanya berasal dari host native. Pemasangan/pembaruan driver, firmware, pemindaian ulang bus, dan tindakan menonaktifkan perangkat belum diaktifkan karena memerlukan layanan kernel/host dengan izin dan pemeriksaan keselamatan.</p>
 </article>;
}
