import React, { useEffect, useRef, useState } from 'react';
import { Download, Plus, Trash2, Save, Palette, Mail, HelpCircle, Package, Code2 } from 'lucide-react';

type Mode='editor'|'spreadsheet'|'presentation'|'design'|'mail'|'help'|'store';
const STORAGE='nusantara-workspace-';
export default function AplikasiKerja({mode,onOpenApp}:{mode:Mode;onOpenApp?:(id:'berkas'|'pengaturan'|'kalkulator'|'kalender'|'dokumen')=>void}) {
 if(mode==='editor')return <Editor />;
 if(mode==='spreadsheet')return <LembarKerja />;
 if(mode==='presentation')return <Presentasi />;
 if(mode==='design')return <StudioDesain />;
 if(mode==='mail')return <Surat />;
 if(mode==='help')return <Bantuan />;
 return <Toko onOpenApp={onOpenApp}/>;
}
function Editor(){
 const [kode,setKode]=useState(()=>{try{return localStorage.getItem(STORAGE+'editor')??'program HaloNusantara\n\n mulai\n    tampilkan("Halo, Nusantara!")\n selesai';}catch{return '';}});
 const [status,setStatus]=useState('Siap');
 const simpan=()=>{try{localStorage.setItem(STORAGE+'editor',kode);setStatus('Kode tersimpan di perangkat.');}catch{setStatus('Penyimpanan lokal tidak tersedia.');}};
 return <section className="nd-work-editor"><header><Code2/><b>Editor NUSANTARA</b><button onClick={simpan}><Save size={14}/> Simpan</button></header><textarea spellCheck={false} value={kode} onChange={e=>{setKode(e.target.value);setStatus('Perubahan belum disimpan.');}} aria-label="Editor kode"/><footer><span>Bahasa NUSANTARA</span><span>{status}</span></footer></section>;
}
function LembarKerja(){
 const [cells,setCells]=useState<string[][]>(()=>Array.from({length:8},()=>Array(6).fill('')));
 const update=(r:number,c:number,v:string)=>setCells(old=>old.map((row,i)=>i===r?row.map((x,j)=>j===c?v:x):row));
 const ekspor=()=>{const csv=cells.map(row=>row.map(v=>'"'+v.replace(/"/g,'""')+'"').join(',')).join('\n');const url=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));const a=document.createElement('a');a.href=url;a.download='lembar-kerja-nusantara.csv';a.click();URL.revokeObjectURL(url);};
 return <section className="nd-sheet"><header><div><b>Lembar Kerja</b><small>Edit sel secara langsung, lalu ekspor menjadi CSV.</small></div><button onClick={ekspor}><Download size={14}/> Ekspor CSV</button></header><div className="nd-sheet-scroll"><table><thead><tr><th>#</th>{['A','B','C','D','E','F'].map(x=><th key={x}>{x}</th>)}</tr></thead><tbody>{cells.map((row,i)=><tr key={i}><th>{i+1}</th>{row.map((v,j)=><td key={j}><input aria-label={'Sel '+(i+1)+(j+1)} value={v} onChange={e=>update(i,j,e.target.value)}/></td>)}</tr>)}</tbody></table></div><button className="nd-sheet-add" onClick={()=>setCells(v=>[...v,Array(6).fill('')])}><Plus size={14}/> Tambah baris</button></section>;
}
function Presentasi(){
 const [slides,setSlides]=useState([{title:'Selamat Datang',body:'Perkenalkan ide Anda di sini.'}]);const [index,setIndex]=useState(0);
 const slide=slides[index];
 const update=(key:'title'|'body',value:string)=>setSlides(v=>v.map((s,i)=>i===index?{...s,[key]:value}:s));
 return <section className="nd-presentation"><header><b>Presentasi</b><span>Slide {index+1} dari {slides.length}</span></header><article><small>NUSANTARA PRESENTATION</small><input aria-label="Judul slide" value={slide.title} onChange={e=>update('title',e.target.value)}/><textarea aria-label="Isi slide" value={slide.body} onChange={e=>update('body',e.target.value)} placeholder="Tuliskan poin utama..."/></article><footer><button disabled={index===0} onClick={()=>setIndex(i=>i-1)}>Sebelumnya</button><button onClick={()=>{setSlides(v=>[...v,{title:'Slide Baru',body:''}]);setIndex(slides.length);}}><Plus size={14}/> Tambah slide</button><button disabled={index===slides.length-1} onClick={()=>setIndex(i=>i+1)}>Berikutnya</button><button disabled={slides.length===1} onClick={()=>{setSlides(v=>v.filter((_,i)=>i!==index));setIndex(Math.max(0,index-1));}}><Trash2 size={14}/></button></footer></section>;
}
function StudioDesain(){
 const canvas=useRef<HTMLCanvasElement>(null);const drawing=useRef(false);const [warna,setWarna]=useState('#244c72');const [ukuran,setUkuran]=useState(5);
 const titik=(e:React.PointerEvent<HTMLCanvasElement>,mulai:boolean)=>{const el=canvas.current;if(!el)return;const rect=el.getBoundingClientRect();const ctx=el.getContext('2d');if(!ctx)return;const x=(e.clientX-rect.left)*el.width/rect.width,y=(e.clientY-rect.top)*el.height/rect.height;if(mulai){drawing.current=true;el.setPointerCapture(e.pointerId);ctx.beginPath();ctx.moveTo(x,y);}else if(drawing.current){ctx.lineTo(x,y);ctx.strokeStyle=warna;ctx.lineWidth=ukuran;ctx.lineCap='round';ctx.lineJoin='round';ctx.stroke();}};
 return <section className="nd-design"><header><div><Palette/><b>Studio Desain</b></div><label>Warna<input type="color" value={warna} onChange={e=>setWarna(e.target.value)}/></label><label>Ukuran<input type="range" min="1" max="24" value={ukuran} onChange={e=>setUkuran(Number(e.target.value))}/></label><button onClick={()=>{const c=canvas.current?.getContext('2d');if(c)c.clearRect(0,0,canvas.current!.width,canvas.current!.height);}}>Bersihkan</button></header><canvas ref={canvas} width={1000} height={620} onPointerDown={e=>titik(e,true)} onPointerMove={e=>titik(e,false)} onPointerUp={()=>{drawing.current=false;}} onPointerLeave={()=>{drawing.current=false;}} aria-label="Kanvas menggambar"/></section>;
}
function Surat(){
 const [to,setTo]=useState(''),[subject,setSubject]=useState(''),[body,setBody]=useState('');
 const kirim=(e:React.FormEvent)=>{e.preventDefault();const url='mailto:'+encodeURIComponent(to)+'?subject='+encodeURIComponent(subject)+'&body='+encodeURIComponent(body);window.location.href=url;};
 return <form className="nd-mail" onSubmit={kirim}><div><Mail/><h2>Tulis Surat</h2><p>Pesan akan diteruskan ke aplikasi email default perangkat.</p></div><label>Kepada<input type="email" required value={to} onChange={e=>setTo(e.target.value)} placeholder="nama@contoh.com"/></label><label>Subjek<input required value={subject} onChange={e=>setSubject(e.target.value)} placeholder="Subjek pesan"/></label><label>Pesan<textarea required value={body} onChange={e=>setBody(e.target.value)} placeholder="Tulis pesan..."/></label><button type="submit">Buka aplikasi email ↗</button></form>;
}
function Bantuan(){
 return <section className="nd-help"><header><HelpCircle/><h2>Pusat Bantuan NUSANTARA</h2></header><details><summary>Bagaimana membuka aplikasi?</summary><p>Buka menu utama di dock, cari aplikasi, lalu pilih ikonnya. Aplikasi yang sedang berjalan ditandai titik pada dock.</p></details><details><summary>Bagaimana menyimpan dokumen?</summary><p>Pilih Pengolah Kata, tulis dokumen, lalu tekan Simpan. Pratinjau ini menyimpan data pada penyimpanan lokal browser.</p></details><details><summary>Apakah terminal menjalankan perintah Linux?</summary><p>Belum. Terminal pratinjau hanya menyediakan perintah bantuan, versi, dan bersihkan. Perintah OS belum dieksekusi.</p></details><details><summary>Apakah NUSANTARA sudah siap dipasang?</summary><p>Shell ini masih dalam pengembangan dan belum menjadi bukti installer desktop native siap produksi.</p></details></section>;
}
function Toko({onOpenApp}:{onOpenApp?: (id:'berkas'|'pengaturan'|'kalkulator'|'kalender'|'dokumen')=>void}){
 const daftar=[['Pengolah Kata','dokumen'],['Kalkulator','kalkulator'],['Kalender','kalender'],['Pengelola Berkas','berkas'],['Pengaturan','pengaturan']] as const;
 return <section className="nd-store"><header><Package/><h2>Toko Aplikasi</h2><p>Aplikasi bawaan yang tersedia di desktop pratinjau.</p></header>{daftar.map(([nama,id])=><article key={id}><span>{nama}</span><button onClick={()=>onOpenApp?.(id)}>Buka</button></article>)}<small>Instalasi paket pihak ketiga belum diaktifkan pada build ini.</small></section>;
}
