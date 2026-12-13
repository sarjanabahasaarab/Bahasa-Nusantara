import React, { useCallback, useEffect, useMemo, useState } from 'react';
import { Laptop, RefreshCw, ShieldAlert, Smartphone, Tablet, Trash2, Monitor, LogOut } from 'lucide-react';
import { LayananPerangkatAkun, type PerangkatAkun } from './settings/layanan-perangkat-akun';

const layanan = new LayananPerangkatAkun();
const namaPlatform: Record<string,string> = { nusantara:'NUSANTARA OS', android:'Android', ios:'iOS', windows:'Windows', macos:'macOS', linux:'Linux', web:'Peramban web', lainnya:'Platform lain' };
const waktu = (nilai: string | number) => {
  const tanggal = new Date(typeof nilai === 'number' ? nilai : nilai);
  return Number.isNaN(tanggal.getTime()) ? 'Tidak diketahui' : tanggal.toLocaleString('id-ID',{dateStyle:'medium',timeStyle:'short'});
};
const ikonPlatform = (platform: string) => ['android','ios'].includes(platform) ? <Smartphone size={18}/> : platform === 'web' ? <Tablet size={18}/> : platform === 'nusantara' ? <Monitor size={18}/> : <Laptop size={18}/>;

export default function PengelolaanPerangkatAkunPanel() {
  const [perangkat,setPerangkat] = useState<PerangkatAkun[]>([]);
  const [memuat,setMemuat] = useState(false);
  const [aksi,setAksi] = useState<string|null>(null);
  const [pesan,setPesan] = useState('Memeriksa perangkat yang terhubung…');
  const [gagal,setGagal] = useState(false);
  const jumlahLain = useMemo(()=>perangkat.filter(item=>!item.perangkatSaatIni).length,[perangkat]);
  const muat = useCallback(async()=>{
    setMemuat(true);
    const hasil=await layanan.daftar();
    setPerangkat(hasil.perangkat);
    setPesan(hasil.sukses ? (hasil.perangkat.length ? 'Daftar perangkat berhasil dimuat.' : 'Belum ada perangkat yang terdaftar pada sesi ini.') : hasil.pesan || 'Daftar perangkat tidak tersedia.');
    setGagal(!hasil.sukses);
    setMemuat(false);
  },[]);
  useEffect(()=>{void muat();},[muat]);

  const cabutSatu=async(item:PerangkatAkun)=>{
    if(item.perangkatSaatIni || !window.confirm('Cabut akses perangkat “'+item.namaPerangkat+'”? Sesi pada perangkat tersebut akan dikeluarkan.')) return;
    setAksi(item.idPerangkat); setPesan('Memproses pencabutan perangkat…');
    const hasil=await layanan.cabut(item.idPerangkat);
    setPesan(hasil.pesan || 'Pencabutan tidak dapat dipastikan.'); setGagal(!hasil.sukses);
    if(hasil.sukses) await muat();
    setAksi(null);
  };
  const cabutLain=async()=>{
    if(!jumlahLain || !window.confirm('Cabut semua perangkat lain? Perangkat yang sedang digunakan akan tetap masuk.')) return;
    setAksi('lainnya'); setPesan('Memproses pencabutan seluruh perangkat lain…');
    const hasil=await layanan.cabutLainnya();
    setPesan(hasil.pesan || 'Pencabutan tidak dapat dipastikan.'); setGagal(!hasil.sukses);
    if(hasil.sukses) await muat();
    setAksi(null);
  };

  return <section className="nsp-account-devices" aria-label="Perangkat dan sesi akun">
    <header><div><h3><Smartphone size={16}/> Perangkat dan sesi akun</h3><p>Periksa perangkat yang pernah masuk dan cabut akses yang tidak dikenal.</p></div>
      <div className="nsp-device-actions"><button type="button" onClick={()=>void muat()} disabled={memuat||!!aksi}><RefreshCw size={14}/>{memuat?'Memuat…':'Muat ulang'}</button>
        <button type="button" className="danger" onClick={()=>void cabutLain()} disabled={!jumlahLain||!!aksi||memuat}><LogOut size={14}/>Cabut perangkat lain</button></div>
    </header>
    <div className={'nsp-device-feedback'+(gagal?' error':'')} role="status">{gagal?<ShieldAlert size={15}/>:null}{pesan}</div>
    {perangkat.length>0 && <div className="nsp-account-device-list">{perangkat.map(item=><article className="nsp-account-device" key={item.idPerangkat}>
      <span className="nsp-account-device-icon">{ikonPlatform(item.platform)}</span>
      <div className="nsp-account-device-main"><b>{item.namaPerangkat || namaPlatform[item.platform]}</b><small>{namaPlatform[item.platform]}{item.versiAplikasi?' · '+item.versiAplikasi:''}</small>
        <small>Terakhir aktif: {waktu(item.terakhirAktifPada)} · Terdaftar: {waktu(item.dibuatPada)}</small>
      </div>
      {item.perangkatSaatIni?<span className="nsp-device-current">Perangkat ini</span>:<button type="button" className="nsp-device-revoke" onClick={()=>void cabutSatu(item)} disabled={!!aksi||memuat}><Trash2 size={14}/>{aksi===item.idPerangkat?'Memproses…':'Cabut akses'}</button>}
    </article>)}</div>}
    <p className="nsp-device-disclaimer">ID sesi dan identitas internal tidak ditampilkan. Pencabutan hanya dianggap berhasil setelah server mengonfirmasi. Perangkat yang sedang digunakan tidak dapat dicabut dari panel ini.</p>
  </section>;
}
