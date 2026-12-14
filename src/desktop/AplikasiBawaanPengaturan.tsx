import React,{useCallback,useEffect,useState} from 'react';
import {RefreshCw,AppWindow,ShieldAlert,ShieldCheck} from 'lucide-react';
import {aturAsosiasiAplikasiBawaan,bacaAsosiasiAplikasiBawaan,JENIS_ASOSIASI_BAWAAN,type EntriAsosiasiBawaan} from './settings/layanan-aplikasi-bawaan';
import './PusatPengaturan.css';
export default function AplikasiBawaanPengaturan(){
 const [entri,setEntri]=useState<EntriAsosiasiBawaan[]>([]);
 const [tersedia,setTersedia]=useState(false);
 const [pesan,setPesan]=useState('Memuat asosiasi…');
 const [memuat,setMemuat]=useState(false);
 const [sibuk,setSibuk]=useState<string|null>(null);
 const muat=useCallback(async()=>{
  setMemuat(true); const hasil=await bacaAsosiasiAplikasiBawaan();
  setTersedia(hasil.tersedia);setEntri(hasil.entri);setPesan(hasil.pesan);setMemuat(false);
 },[]);
 useEffect(()=>{void muat();},[muat]);
 const ubah=async(jenis:string,idAplikasi:string)=>{
  if(sibuk)return;setSibuk(jenis);
  const hasil=await aturAsosiasiAplikasiBawaan(jenis,idAplikasi);
  setPesan(hasil.pesan);await muat();setSibuk(null);
 };
 return <section className="nsp-app-manager" aria-label="Aplikasi bawaan">
  <header className="nsp-app-toolbar"><div><h3>Aplikasi bawaan</h3><p>Tentukan aplikasi pembuka berkas dan tautan untuk seluruh desktop.</p></div>
   <button type="button" onClick={()=>void muat()} disabled={memuat}><RefreshCw size={15}/>{memuat?'Memuat…':'Muat ulang'}</button></header>
  <div className={'nsp-app-status'+(tersedia?' ready':'')} role="status">{tersedia?<ShieldCheck size={17}/>:<ShieldAlert size={17}/>}<span>{pesan}</span></div>
  {!tersedia&&<p className="nsp-notice">Mode aman: tidak ada aplikasi bawaan yang ditebak atau diubah. Hubungkan layanan host native untuk mengaktifkan pengelolaan asosiasi.</p>}
  {tersedia&&JENIS_ASOSIASI_BAWAAN.map(jenis=>{
   const saatIni=entri.find(x=>x.jenis===jenis.jenis);
   return <article className="nsp-app-item" key={jenis.jenis}>
    <span className="nsp-app-icon"><AppWindow size={20}/></span>
    <div className="nsp-app-main"><b>{jenis.label}</b><small>{jenis.ekstensi}</small>
     <strong>{saatIni?(saatIni.tersedia?saatIni.namaAplikasi:'Aplikasi tidak tersedia'):'Belum diatur'}</strong>
     {saatIni&&<small>ID aplikasi: {saatIni.idAplikasi}</small>}
     {saatIni&&!saatIni.tersedia&&<small role="alert">Asosiasi menunjuk aplikasi yang tidak terdeteksi.</small>}
    </div>
    <button type="button" disabled={sibuk!==null} onClick={()=>{
      const id=window.prompt('Masukkan ID aplikasi terpasang yang akan dijadikan aplikasi bawaan:');
      if(id)void ubah(jenis.jenis,id.trim());
    }}>{sibuk===jenis.jenis?'Menyimpan…':'Pilih aplikasi'}</button>
   </article>;
  })}
  <small>Host native wajib memverifikasi aplikasi benar-benar terpasang, kompatibel dengan jenis berkas, dan diizinkan untuk pengguna aktif sebelum menerapkan asosiasi. Pemilihan melalui dialog aplikasi native akan menggantikan masukan ID pada integrasi berikutnya.</small>
 </section>;
}
