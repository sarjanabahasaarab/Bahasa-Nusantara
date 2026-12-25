import React, { useEffect, useMemo, useState } from 'react';
import { ChevronLeft, ChevronRight, CalendarDays } from 'lucide-react';

export default function AplikasiKalender() {
  const [bulan, setBulan] = useState(() => new Date(new Date().getFullYear(), new Date().getMonth(), 1));
  const [terpilih, setTerpilih] = useState(() => new Date().toISOString().slice(0,10));
  const [agenda, setAgenda] = useState<Record<string,string>>({});
  const tanggal = useMemo(() => {
    const awal = new Date(bulan.getFullYear(), bulan.getMonth(), 1);
    const mulai = new Date(awal); mulai.setDate(1 - ((awal.getDay()+6)%7));
    return Array.from({length:42},(_,i)=>{const d=new Date(mulai);d.setDate(mulai.getDate()+i);return d;});
  },[bulan]);
  const kunci = (d:Date) => [d.getFullYear(),String(d.getMonth()+1).padStart(2,'0'),String(d.getDate()).padStart(2,'0')].join('-');
  useEffect(()=>{try{const saved=localStorage.getItem('nusantara-calendar-agenda-v1');if(saved){const parsed=JSON.parse(saved);if(parsed&&typeof parsed==='object'&&!Array.isArray(parsed))setAgenda(parsed as Record<string,string>);}}catch{/* Data agenda rusak diabaikan. */}},[]);
  useEffect(()=>{try{localStorage.setItem('nusantara-calendar-agenda-v1',JSON.stringify(agenda));}catch{/* Penyimpanan lokal mungkin tidak tersedia. */}},[agenda]);
  const catatan = agenda[terpilih] ?? '';
  return <section className="nd-calendar">
    <header><div><small>AGENDA PRIBADI</small><h2>{bulan.toLocaleDateString('id-ID',{month:'long',year:'numeric'})}</h2></div><div className="nd-calendar-nav"><button aria-label="Bulan sebelumnya" onClick={()=>setBulan(d=>new Date(d.getFullYear(),d.getMonth()-1,1))}><ChevronLeft/></button><button aria-label="Hari ini" onClick={()=>{const d=new Date();setBulan(new Date(d.getFullYear(),d.getMonth(),1));setTerpilih(kunci(d));}}>Hari ini</button><button aria-label="Bulan berikutnya" onClick={()=>setBulan(d=>new Date(d.getFullYear(),d.getMonth()+1,1))}><ChevronRight/></button></div></header>
    <div className="nd-calendar-layout"><div className="nd-calendar-grid">{['Sen','Sel','Rab','Kam','Jum','Sab','Min'].map(x=><b key={x}>{x}</b>)}{tanggal.map(d=><button key={kunci(d)} className={(d.getMonth()!==bulan.getMonth()?'muted ':'')+(kunci(d)===terpilih?'selected ':'')+(agenda[kunci(d)]?'has-note':'')} onClick={()=>setTerpilih(kunci(d))}>{d.getDate()}</button>)}</div>
    <aside><div className="nd-calendar-date"><CalendarDays/><b>{new Date(terpilih+'T12:00:00').toLocaleDateString('id-ID',{weekday:'long',day:'numeric',month:'long'})}</b></div><label>Catatan agenda<textarea value={catatan} onChange={e=>setAgenda(v=>({...v,[terpilih]:e.target.value.slice(0,2000)}))} placeholder="Tambahkan agenda atau pengingat..."/></label><small>Catatan disimpan di perangkat ini.</small></aside></div>
  </section>;
}
