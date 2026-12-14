import React,{useCallback,useEffect,useState} from 'react';
import {RefreshCw,Package,Activity} from 'lucide-react';
import {normalisasiKomponenPerangkatLunak,normalisasiLayananSistem,type KomponenPerangkatLunak,type LayananSistem} from './settings/inventaris-perangkat-lunak';
export default function ManajemenPerangkatLunak({tampilan='perangkat-lunak'}:{tampilan?:'perangkat-lunak'|'layanan'}){
 const [tab,setTab]=useState<'perangkat-lunak'|'layanan'>(tampilan);
 const [komponen,setKomponen]=useState<KomponenPerangkatLunak[]>([]);
 const [layanan,setLayanan]=useState<LayananSistem[]>([]);
 const [status,setStatus]=useState<'memuat'|'tersedia'|'kosong'|'tidak-tersedia'|'gagal'>('memuat');
 const [memuat,setMemuat]=useState(false);
 const muat=useCallback(async()=>{
  const host=typeof window!=='undefined'?window.nusantaraNative?.perangkatLunak:undefined;
  if(!host){setKomponen([]);setLayanan([]);setStatus('tidak-tersedia');return;}
  setMemuat(true);setStatus('memuat');
  try{
   const hasil=await Promise.all([host.bacaInventaris(),host.bacaLayanan()]);
   const a=normalisasiKomponenPerangkatLunak(hasil[0]),b=normalisasiLayananSistem(hasil[1]);
   if(!a||!b){setKomponen([]);setLayanan([]);setStatus('gagal');}
   else{setKomponen(a);setLayanan(b);setStatus(a.length||b.length?'tersedia':'kosong');}
  }catch{setKomponen([]);setLayanan([]);setStatus('gagal');}
  finally{setMemuat(false);}
 },[]);
 useEffect(()=>{void muat();},[muat]);
 const data=tab==='perangkat-lunak'?komponen:layanan;
 const label=status==='tersedia'?'Inventaris berhasil dibaca dari host native.':status==='kosong'?'Host native melaporkan inventaris kosong.':status==='memuat'?'Membaca inventaris…':status==='gagal'?'Data inventaris tidak valid atau layanan gagal dibaca.':'Host native belum menyediakan inventaris perangkat lunak dan layanan.';
 return <article className="nsp-software-panel">
  <header><div><small>PENGELOLA SISTEM</small><h3>{tab==='perangkat-lunak'?'Perangkat Lunak Sistem':'Layanan Sistem'}</h3><p>Komponen, runtime, pustaka, dan proses layanan yang dilaporkan host.</p></div><button type="button" onClick={()=>void muat()} disabled={memuat}><RefreshCw size={14}/>{memuat?'Memuat…':'Perbarui'}</button></header>
  <nav className="nsp-software-tabs" aria-label="Jenis inventaris"><button type="button" className={tab==='perangkat-lunak'?'active':''} aria-pressed={tab==='perangkat-lunak'} onClick={()=>setTab('perangkat-lunak')}><Package size={14}/> Perangkat lunak</button><button type="button" className={tab==='layanan'?'active':''} aria-pressed={tab==='layanan'} onClick={()=>setTab('layanan')}><Activity size={14}/> Layanan</button></nav>
  <div className={'nsp-software-status'+(status==='tersedia'?' ready':'')} role="status">{label}</div>
  {status==='tersedia'&&<><b>{data.length.toLocaleString('id-ID')} {tab==='perangkat-lunak'?'komponen':'layanan'} terdaftar</b><div className="nsp-software-list">{tab==='perangkat-lunak'?komponen.map(item=><section className="nsp-software-item" key={item.id}><b>{item.nama}</b><span>{item.kategori}</span><small>ID: {item.id}</small>{item.versi&&<small>Versi: {item.versi}</small>}{item.sumber&&<small>Sumber: {item.sumber}</small>}{item.status&&<small>Status: {item.status}</small>}</section>):layanan.map(item=><section className="nsp-software-item" key={item.id}><b>{item.nama}</b><span>Status: {item.status}</span><small>ID: {item.id}</small>{item.mulaiOtomatis!==undefined&&<small>Mulai otomatis: {item.mulaiOtomatis?'Ya':'Tidak'}</small>}{item.deskripsi&&<small>{item.deskripsi}</small>}</section>)}</div></>}
  <p className="nsp-software-foot">Mode saat ini hanya membaca inventaris. Pemasangan/penghapusan komponen, pembaruan runtime, serta mulai atau hentikan layanan belum diaktifkan sampai tersedia otorisasi host, pemeriksaan dependensi, dan mekanisme pemulihan.</p>
 </article>;
}
