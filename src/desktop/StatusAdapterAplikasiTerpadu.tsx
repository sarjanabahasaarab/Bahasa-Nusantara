import React,{useEffect,useState} from 'react';
import {RefreshCw,ShieldCheck,ShieldAlert} from 'lucide-react';
import {bacaAdapterAplikasiTerpadu,type AdapterAplikasiTerpadu} from './settings/layanan-adapter-aplikasi-terpadu';
const NAMA:Record<string,string>={linux:'Linux',windows:'Windows',macos:'macOS',android:'Android',nusantara:'NUSANTARA OS'};
const OPERASI:Record<string,string>={inventaris:'Inventaris',pasang:'Pemasangan',hapus:'Penghapusan',perbarui:'Pembaruan',pulihkan:'Pemulihan'};
export default function StatusAdapterAplikasiTerpadu(){
 const [data,setData]=useState<AdapterAplikasiTerpadu[]>([]),[tersedia,setTersedia]=useState(false),[pesan,setPesan]=useState('Memuat kemampuan adapter…'),[memuat,setMemuat]=useState(false);
 const muat=async()=>{setMemuat(true);const hasil=await bacaAdapterAplikasiTerpadu();setData(hasil.adapter);setTersedia(hasil.tersedia);setPesan(hasil.pesan);setMemuat(false);};
 useEffect(()=>{void muat();},[]);
 return <section className="nsp-adapter-panel" aria-label="Kesiapan adapter aplikasi">
  <header><div><b>Adapter pemasangan lintas platform</b><p>Kapabilitas yang dilaporkan host native. Daftar ini tidak memasang atau menjalankan aplikasi.</p></div><button type="button" onClick={()=>void muat()} disabled={memuat}><RefreshCw size={14}/>{memuat?'Memuat…':'Muat ulang'}</button></header>
  <div className={'nsp-app-status'+(tersedia?' ready':'')} role="status">{tersedia?<ShieldCheck size={16}/>:<ShieldAlert size={16}/>}<span>{pesan}</span></div>
  {tersedia&&data.length>0&&<div className="nsp-adapter-list">{data.map(item=><article key={item.id}><div><b>{NAMA[item.platform]} · {item.format.toUpperCase()}</b><small>{item.id}</small><small>{item.keterangan}</small></div><div><span className={'nsp-adapter-state'+(item.tersedia?' ready':'')}>{item.tersedia?'Tersedia':'Tidak tersedia'}</span><small>{item.operasi.length?item.operasi.map(x=>OPERASI[x]).join(' · '):'Tidak ada operasi aktif'}</small></div></article>)}</div>}
  {tersedia&&data.length===0&&<p className="nsp-empty">Host belum melaporkan adapter yang tersedia.</p>}
  <small>Operasi yang tercantum tetap harus meminta otorisasi, memverifikasi tanda tangan dan dependensi, serta mencatat transaksi di host. Format yang belum memiliki adapter tidak dapat dipasang melalui panel ini.</small>
 </section>;
}
