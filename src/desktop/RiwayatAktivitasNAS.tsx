import React, { useCallback, useEffect, useState } from 'react';
import { RefreshCw, ShieldCheck, AlertTriangle, Clock3, Package, Trash2, SearchCheck } from 'lucide-react';
import { bacaRiwayatAuditNAS, type EntriRiwayatAuditNAS } from './settings/layanan-riwayat-audit-nas';

function waktuLokal(nilai: string): string {
  return new Date(nilai).toLocaleString('id-ID', {
    dateStyle: 'medium', timeStyle: 'medium',
  });
}
function namaTindakan(tindakan: EntriRiwayatAuditNAS['tindakan']): string {
  return tindakan === 'pasang' ? 'Pemasangan aplikasi'
    : tindakan === 'hapus' ? 'Penghapusan aplikasi' : 'Pemeriksaan paket';
}

export default function RiwayatAktivitasNAS() {
  const [entri, setEntri] = useState<EntriRiwayatAuditNAS[]>([]);
  const [pesan, setPesan] = useState('Riwayat aktivitas belum dimuat.');
  const [tersedia, setTersedia] = useState(false);
  const [memuat, setMemuat] = useState(false);

  const muat = useCallback(async () => {
    setMemuat(true);
    const hasil = await bacaRiwayatAuditNAS(100);
    setTersedia(hasil.tersedia);
    setEntri(hasil.tersedia ? hasil.entri : []);
    setPesan(hasil.pesan);
    setMemuat(false);
  }, []);

  useEffect(() => { void muat(); }, [muat]);

  return <section className="nsp-audit" aria-label="Riwayat aktivitas keamanan">
    <header className="nsp-audit-toolbar">
      <div><h3>Riwayat aktivitas paket NAS</h3><p>Catatan pemeriksaan, pemasangan, dan penghapusan aplikasi .NAS.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={15}/> {memuat ? 'Memuat…' : 'Muat ulang'}</button>
    </header>
    <div className={'nsp-audit-status' + (tersedia ? ' ready' : '')} role="status">
      {tersedia ? <ShieldCheck size={17}/> : <AlertTriangle size={17}/>}
      <span>{pesan}</span>
    </div>
    {tersedia && <div className="nsp-audit-count"><SearchCheck size={14}/> {entri.length} rekaman terbaru telah diverifikasi host</div>}
    {tersedia && entri.length > 0 && <ol className="nsp-audit-list">
      {entri.map((item, index) => <li className="nsp-audit-item" key={item.waktu + ':' + item.tindakan + ':' + index}>
        <span className="nsp-audit-icon">{item.tindakan === 'pasang' ? <Package size={17}/> : item.tindakan === 'hapus' ? <Trash2 size={17}/> : <SearchCheck size={17}/>}</span>
        <div className="nsp-audit-main">
          <div className="nsp-audit-title"><b>{namaTindakan(item.tindakan)}</b><span className={'nsp-audit-result ' + (item.berhasil ? 'success' : 'failure')}>{item.berhasil ? 'Berhasil' : 'Gagal'}</span></div>
          <small>{item.idAplikasi ? 'ID aplikasi: ' + item.idAplikasi : 'Paket NAS'}</small>
          <p>{item.alasan}</p>
          <time dateTime={item.waktu}><Clock3 size={12}/> {waktuLokal(item.waktu)}</time>
        </div>
      </li>)}
    </ol>}
    {tersedia && entri.length === 0 && <p className="nsp-audit-empty">Belum ada aktivitas paket NAS yang tercatat.</p>}
    <p className="nsp-audit-note">Riwayat hanya dapat dibaca melalui host yang memberikan izin. Jika verifikasi jurnal gagal atau akses ditolak, daftar tidak ditampilkan. Catatan ini mencakup operasi paket NAS, bukan seluruh aktivitas sistem.</p>
  </section>;
}
