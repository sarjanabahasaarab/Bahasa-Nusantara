import React,{useCallback,useEffect,useState} from 'react';
import {RefreshCw,AppWindow,ShieldAlert,ShieldCheck} from 'lucide-react';
import {aturAsosiasiAplikasiBawaan,bacaAsosiasiAplikasiBawaan,daftarAplikasiBawaan,JENIS_ASOSIASI_BAWAAN,type EntriAsosiasiBawaan,type AplikasiTersediaBawaan} from './settings/layanan-aplikasi-bawaan';
import './PusatPengaturan.css';
export default function AplikasiBawaanPengaturan(){
 const [entri,setEntri]=useState<EntriAsosiasiBawaan[]>([]);
 const [tersedia,setTersedia]=useState(false);
 const [pesan,setPesan]=useState('Memuat asosiasi…');
 const [memuat,setMemuat]=useState(false);
 const [sibuk,setSibuk]=useState<string|null>(null);
 const [jenisAktif,setJenisAktif]=useState<string|null>(null);
 const [pilihan,setPilihan]=useState<Record<string,string>>({});
 const [katalog,setKatalog]=useState<Record<string,AplikasiTersediaBawaan[]>>({});
 const [memuatJenis,setMemuatJenis]=useState<string|null>(null);
 const muat=useCallback(async()=>{
  setMemuat(true);const hasil=await bacaAsosiasiAplikasiBawaan();
  setTersedia(hasil.tersedia);setEntri(hasil.entri);setPesan(hasil.pesan);setMemuat(false);
 },[]);
 useEffect(()=>{void muat();},[muat]);
 const bukaPemilih=async(jenis:string)=>{
  setJenisAktif(jenis);setMemuatJenis(jenis);
  const hasil=await daftarAplikasiBawaan(jenis);
  setKatalog(s=>({...s,[jenis]:hasil.aplikasi}));setPesan(hasil.pesan);setMemuatJenis(null);
  if(!hasil.tersedia)setJenisAktif(null);
 };
 const ubah=async(jenis:string)=>{
  const idAplikasi=pilihan[jenis];if(!idAplikasi||sibuk)return;
  setSibuk(jenis);const hasil=await aturAsosiasiAplikasiBawaan(jenis,idAplikasi);
  setPesan(hasil.pesan);setJenisAktif(null);await muat();setSibuk(null);
 };
 return <section className="nsp-app-manager" aria-label="Aplikasi bawaan">
  <header className="nsp-app-toolbar"><div><h3>Aplikasi bawaan</h3><p>Tentukan aplikasi pembuka berkas dan tautan dari daftar aplikasi yang benar-benar terpasang.</p></div>
   <button type="button" onClick={()=>void muat()} disabled={memuat}><RefreshCw size={15}/>{memuat?'Memuat…':'Muat ulang'}</button></header>
  <div className={'nsp-app-status'+(tersedia?' ready':'')} role="status">{tersedia?<ShieldCheck size={17}/>:<ShieldAlert size={17}/>}<span>{pesan}</span></div>
  {!tersedia&&<p className="nsp-notice">Mode aman: host native belum tersedia. Tidak ada aplikasi contoh atau asosiasi yang direkayasa.</p>}
  {tersedia&&JENIS_ASOSIASI_BAWAAN.map(jenis=>{
   const saatIni=entri.find(x=>x.jenis===jenis.jenis);
   const daftar=katalog[jenis.jenis]??[];
   return <article className="nsp-app-item" key={jenis.jenis}>
    <span className="nsp-app-icon"><AppWindow size={20}/></span>
    <div className="nsp-app-main"><b>{jenis.label}</b><small>{jenis.ekstensi}</small>
     <strong>{saatIni?(saatIni.tersedia?saatIni.namaAplikasi:'Aplikasi tidak tersedia'):'Belum diatur'}</strong>
     {saatIni&&<small>ID aplikasi: {saatIni.idAplikasi}</small>}
     {saatIni&&!saatIni.tersedia&&<small role="alert">Asosiasi menunjuk aplikasi yang tidak terdeteksi.</small>}
    </div>
    <button type="button" disabled={sibuk!==null||memuatJenis!==null} onClick={()=>void bukaPemilih(jenis.jenis)}>{memuatJenis===jenis.jenis?'Memuat…':'Pilih aplikasi'}</button>
    {jenisAktif===jenis.jenis&&<div className="nsp-app-picker" role="group" aria-label={'Pilih aplikasi untuk '+jenis.label}>
      <label htmlFor={'aplikasi-bawaan-'+jenis.jenis}>Aplikasi terpasang yang kompatibel</label>
      <select id={'aplikasi-bawaan-'+jenis.jenis} value={pilihan[jenis.jenis]??''} onChange={e=>setPilihan(s=>({...s,[jenis.jenis]:e.target.value}))}>
       <option value="">Pilih aplikasi…</option>
       {daftar.map(app=><option key={app.id} value={app.id}>{app.nama}{app.versi?' · '+app.versi:''}</option>)}
      </select>
      {daftar.length===0&&<small>Tidak ada aplikasi kompatibel yang dilaporkan host.</small>}
      <button type="button" disabled={!pilihan[jenis.jenis]||sibuk!==null} onClick={()=>void ubah(jenis.jenis)}>{sibuk===jenis.jenis?'Menerapkan…':'Jadikan bawaan'}</button>
      <button type="button" onClick={()=>setJenisAktif(null)}>Batal</button>
    </div>}
   </article>;
  })}
  <small>Daftar aplikasi dan dukungan format berasal dari host native. Host tetap wajib memvalidasi instalasi, izin pengguna, kompatibilitas, serta mengonfirmasi perubahan asosiasi.</small>
 </section>;
}
