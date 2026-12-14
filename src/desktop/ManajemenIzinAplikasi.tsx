import React, { useCallback, useEffect, useState } from 'react';
import { RefreshCw, ShieldCheck, ShieldAlert } from 'lucide-react';
import { aturIzinAplikasi, bacaIzinAplikasi, type EntriIzinAplikasi } from './settings/layanan-izin-aplikasi';
import './PusatPengaturan.css';
export default function ManajemenIzinAplikasi() {
  const [entri, setEntri] = useState<EntriIzinAplikasi[]>([]);
  const [tersedia, setTersedia] = useState(false);
  const [pesan, setPesan] = useState('Memuat status izin…');
  const [memuat, setMemuat] = useState(false);
  const [sibuk, setSibuk] = useState<string | null>(null);
  const muat = useCallback(async () => {
    setMemuat(true);
    const hasil = await bacaIzinAplikasi();
    setTersedia(hasil.tersedia); setEntri(hasil.entri); setPesan(hasil.pesan); setMemuat(false);
  }, []);
  useEffect(() => { void muat(); }, [muat]);
  const ubah = async (item: EntriIzinAplikasi) => {
    const kunci = item.idAplikasi + ':' + item.izin;
    if (sibuk) return;
    setSibuk(kunci);
    const hasil = await aturIzinAplikasi(item.idAplikasi, item.izin, !item.diizinkan);
    setPesan(hasil.pesan);
    // Jangan optimistis mengubah status; baca ulang hasil otoritatif dari host.
    await muat();
    setSibuk(null);
  };
  const grup = entri.reduce<Record<string, EntriIzinAplikasi[]>>((hasil, item) => {
    (hasil[item.idAplikasi] ??= []).push(item); return hasil;
  }, {});
  return <section className="nsp-app-manager" aria-label="Manajemen izin aplikasi">
    <header className="nsp-app-toolbar"><div><h3>Izin aplikasi</h3><p>Kontrol akses aplikasi berdasarkan status yang dilaporkan host native.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={15}/> {memuat ? 'Memuat…' : 'Muat ulang'}</button></header>
    <div className={'nsp-app-status' + (tersedia ? ' ready' : '')} role="status">{tersedia ? <ShieldCheck size={17}/> : <ShieldAlert size={17}/>}<span>{pesan}</span></div>
    {!tersedia && <p className="nsp-notice">Mode aman: izin tidak diasumsikan aktif atau nonaktif, dan tidak ada kontrol perubahan yang ditampilkan sampai host native terhubung.</p>}
    {tersedia && Object.entries(grup).map(([id, items]) => <article className="nsp-app-item" key={id}>
      <div className="nsp-app-main"><b>{items[0].namaAplikasi}</b><small>{id}</small>
        <div className="nsp-app-permissions">{items.map(item => <div className="nsp-app-permission" key={item.izin}>
          <span>{item.izin.replace(/-/g, ' ')}</span>
          <button type="button" disabled={sibuk !== null} aria-pressed={item.diizinkan} onClick={() => void ubah(item)}>
            {sibuk === id + ':' + item.izin ? 'Menyimpan…' : item.diizinkan ? 'Diizinkan · Cabut' : 'Diblokir · Izinkan'}
          </button>
        </div>)}</div>
      </div>
    </article>)}
    {tersedia && entri.length === 0 && <p className="nsp-empty">Host melaporkan belum ada entri izin aplikasi.</p>}
    <small>Host native wajib memeriksa hak administrator, menerapkan perubahan secara atomik, dan mencatat audit. Antarmuka ini tidak menggantikan penegakan izin pada kernel atau layanan sistem.</small>
  </section>;
}
