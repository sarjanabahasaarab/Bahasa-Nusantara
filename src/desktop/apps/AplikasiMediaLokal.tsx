import React, { useEffect, useState } from 'react';

type Mode='audio'|'video'|'gambar';
export default function AplikasiMediaLokal({mode}:{mode:Mode}) {
 const [url,setUrl]=useState('');const [nama,setNama]=useState('');
 useEffect(()=>()=>{if(url)URL.revokeObjectURL(url);},[url]);
 const pilih=(file?:File)=>{if(!file)return;const next=URL.createObjectURL(file);setUrl(old=>{if(old)URL.revokeObjectURL(old);return next;});setNama(file.name);};
 const label=mode==='audio'?'Pemutar Musik':mode==='video'?'Pemutar Video':'Galeri';
 return <section className="nd-media-app"><div className="nd-media-heading"><span>{label}</span><p>Buka berkas {mode==='audio'?'audio':mode==='video'?'video':'gambar'} dari perangkat ini.</p></div><label className="nd-media-picker">Pilih {mode==='audio'?'audio':mode==='video'?'video':'gambar'}<input type="file" accept={mode==='audio'?'audio/*':mode==='video'?'video/*':'image/*'} onChange={e=>pilih(e.target.files?.[0])}/></label>{url?<><b className="nd-media-filename">{nama}</b>{mode==='audio'?<audio controls src={url}/>:mode==='video'?<video controls src={url}/>:<img src={url} alt={nama}/>}</>:<div className="nd-media-empty">Belum ada berkas dipilih</div>}</section>;
}
