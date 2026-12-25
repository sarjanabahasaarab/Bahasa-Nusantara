import React, { useEffect, useState } from 'react';
import { FileText, Save } from 'lucide-react';

const KUNCI='nusantara-document-v1';
export default function AplikasiCatatan() {
 const [judul,setJudul]=useState('Dokumen Baru');
 const [isi,setIsi]=useState('');
 const [status,setStatus]=useState('Siap');
 useEffect(()=>{try{const s=localStorage.getItem(KUNCI);if(s){const v=JSON.parse(s);if(typeof v.judul==='string')setJudul(v.judul);if(typeof v.isi==='string')setIsi(v.isi);}}catch{setStatus('Dokumen tersimpan sebelumnya tidak dapat dibaca.');}},[]);
 const simpan=()=>{try{localStorage.setItem(KUNCI,JSON.stringify({judul,isi,diubah:new Date().toISOString()}));setStatus('Tersimpan di perangkat ini.');}catch{setStatus('Penyimpanan lokal tidak tersedia.');}};
 return <section className="nd-document"><header><div><FileText/><input aria-label="Judul dokumen" value={judul} onChange={e=>setJudul(e.target.value.slice(0,100))}/></div><button onClick={simpan}><Save size={15}/> Simpan</button></header><textarea aria-label="Isi dokumen" value={isi} onChange={e=>{setIsi(e.target.value);setStatus('Perubahan belum disimpan.');}} placeholder="Mulai menulis ide, catatan, atau dokumen di sini..."/><footer><span>{isi.trim()?isi.trim().split(/\s+/).length:0} kata</span><span>{status}</span></footer></section>;
}
