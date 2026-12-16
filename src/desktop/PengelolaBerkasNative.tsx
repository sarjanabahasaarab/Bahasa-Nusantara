import React,{useCallback,useEffect,useState} from 'react';
import {Folder,FileText,Image,Music,Video,RefreshCw,ExternalLink,ShieldAlert} from 'lucide-react';
import {bacaDiretorioBerkas,bukaBerkasDenganNative,type BerkasNative} from './settings/layanan-pengelola-berkas';
import './NusantaraDesktop.css';
export default function PengelolaBerkasNative(){
 const [jalur,setJalur]=useState('/');const [daftar,setDaftar]=useState<BerkasNative[]>([]);
 const [tersedia,setTersedia]=useState(false);const [pesan,setPesan]=useState('Memuat penyimpanan…');
 const [pilihan,setPilihan]=useState<BerkasNative|null>(null);const [sibuk,setSibuk]=useState(false);
 const muat=useCallback(async(lokasi:string)=>{const r=await bacaDiretorioBerkas(lokasi);setTersedia(r.tersedia);setDaftar(r.berkas);setPesan(r.pesan);},[]);
 useEffect(()=>{void muat(jalur);},[jalur,muat]);
 const bukaDengan=async()=>{if(!pilihan||pilihan.jenis!=='berkas'||sibuk)return;setSibuk(true);const r=await bukaBerkasDenganNative(pilihan.jalur);setPesan(r.pesan);setSibuk(false);};
 const ikon=(b:BerkasNative)=>b.jenis==='direktori'?<Folder/>:/\.(png|jpe?g|gif|webp)$/i.test(b.nama)?<Image/>:/\.(mp3|wav|ogg|flac)$/i.test(b.nama)?<Music/>:/\.(mp4|webm|mkv)$/i.test(b.nama)?<Video/>:<FileText/>;
 return <div className="nd-files"><aside><b>Lokasi</b><button onClick={()=>setJalur('/')}>⌂　Beranda</button><button onClick={()=>setJalur('/Dokumen')}>▣　Dokumen</button><button onClick={()=>setJalur('/Unduhan')}>▧　Unduhan</button><button onClick={()=>setJalur('/Gambar')}>◈　Gambar</button><button onClick={()=>setJalur('/Penyimpanan')}>▤　Penyimpanan</button></aside>
 <section><div className="nd-path">{jalur} <button onClick={()=>void muat(jalur)} aria-label="Muat ulang"><RefreshCw size={14}/></button></div>
 <div role="status" className="nd-file-status">{tersedia?pesan:<><ShieldAlert size={15}/> {pesan} Data contoh tidak ditampilkan sebagai berkas nyata.</>}</div>
 {tersedia&&<div className="nd-filegrid">{daftar.map(b=><button className="nd-file" key={b.jalur} onClick={()=>b.jenis==='direktori'?setJalur(b.jalur):setPilihan(b)} onContextMenu={e=>{e.preventDefault();setPilihan(b);}} aria-pressed={pilihan?.jalur===b.jalur}><span>{ikon(b)}</span><small>{b.nama}</small></button>)}</div>}
 {pilihan&&<div className="nd-file-actions"><b>{pilihan.nama}</b><span>{pilihan.jalur}</span>{pilihan.jenis==='berkas'&&<button disabled={!tersedia||sibuk} onClick={()=>void bukaDengan()}><ExternalLink size={15}/>{sibuk?'Membuka…':'Buka dengan aplikasi bawaan'}</button>}<button onClick={()=>setPilihan(null)}>Tutup pilihan</button></div>}
 </section></div>;
}
