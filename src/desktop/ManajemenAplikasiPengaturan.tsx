import React, { useCallback, useEffect, useRef, useState } from 'react';
import { RefreshCw, Package, ShieldCheck, AlertTriangle } from 'lucide-react';
import { bacaInventarisAplikasiNative, type AplikasiTerpasangDesktop } from './settings/layanan-manajemen-aplikasi';
import OperasiPaketNAS from './OperasiPaketNAS';

function ukuran(byte: number | null): string {
  if (byte === null) return 'Tidak dilaporkan';
  if (byte < 1024) return byte + ' B';
  const unit = ['KiB', 'MiB', 'GiB', 'TiB']; let nilai = byte / 1024; let indeks = 0;
  while (nilai >= 1024 && indeks < unit.length - 1) { nilai /= 1024; indeks++; }
  return nilai.toLocaleString('id-ID', { maximumFractionDigits: 1 }) + ' ' + unit[indeks];
}
export default function ManajemenAplikasiPengaturan() {
  const [aplikasi, setAplikasi] = useState<AplikasiTerpasangDesktop[]>([]);
  const [pesan, setPesan] = useState('Inventaris belum dimuat.');
  const [tersedia, setTersedia] = useState(false);
  const [memuat, setMemuat] = useState(false);
  const [pencarian, setPencarian] = useState('');
  const permintaanTerbaru = useRef(0);
  const muat = useCallback(async () => {
    const nomorPermintaan = ++permintaanTerbaru.current;
    setMemuat(true);
    const hasil = await bacaInventarisAplikasiNative();
    if (nomorPermintaan !== permintaanTerbaru.current) return;
    setTersedia(hasil.berhasil);
    setAplikasi(hasil.berhasil ? hasil.aplikasi : []);
    setPesan(hasil.pesan ?? (hasil.berhasil ? 'Inventaris berhasil dibaca dari host.' : 'Inventaris tidak tersedia.'));
    setMemuat(false);
  }, []);
  useEffect(() => { void muat(); return () => { permintaanTerbaru.current++; }; }, [muat]);
  const terlihat = aplikasi.filter(item =>
    [item.nama, item.id, item.versi, item.sumber].join(' ').toLocaleLowerCase('id-ID')
      .includes(pencarian.trim().toLocaleLowerCase('id-ID'))
  );
  return <section className="nsp-app-manager" aria-label="Manajemen aplikasi">
    <header className="nsp-app-toolbar">
      <div><h3>Aplikasi terpasang</h3><p>Inventaris hanya ditampilkan jika dibaca dari layanan host yang tervalidasi.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={15}/> {memuat ? 'Memuat…' : 'Muat ulang'}</button>
    </header>
    <input className="nsp-app-filter" value={pencarian} onChange={event => setPencarian(event.target.value)} placeholder="Cari nama, ID, versi, atau sumber aplikasi" aria-label="Cari aplikasi terpasang"/>
    <div className={'nsp-app-status' + (tersedia ? ' ready' : '')} role="status">
      {tersedia ? <ShieldCheck size={17}/> : <AlertTriangle size={17}/>}<span>{pesan}</span>
    </div>
    {tersedia && <div className="nsp-app-count">{terlihat.length} dari {aplikasi.length} aplikasi terdaftar</div>}
    {tersedia && terlihat.length > 0 && <div className="nsp-app-list">{terlihat.map(item => <article className="nsp-app-item" key={item.id}>
      <span className="nsp-app-icon"><Package size={20}/></span>
      <div className="nsp-app-main"><b>{item.nama}</b><small>{item.id} · Versi {item.versi}</small><small>Sumber: {item.sumber} · Ukuran: {ukuran(item.ukuranByte)}</small>
        {item.izin.length > 0 && <small>Izin: {item.izin.join(', ')}</small>}</div>
      <span className={'nsp-app-health ' + item.status}>{item.status === 'sehat' ? 'Sehat' : item.status === 'perlu-perhatian' ? 'Perlu perhatian' : 'Tidak diketahui'}</span>
    </article>)}</div>}
    {tersedia && terlihat.length === 0 && <p className="nsp-empty">Tidak ada aplikasi yang cocok dengan pencarian.</p>}
    <OperasiPaketNAS aplikasi={aplikasi} onComplete={() => void muat()} />
    <div className="nsp-app-limits"><b>Operasi yang masih dikunci</b>
      <p>Alur pemilihan dan pratinjau .NAS serta konfirmasi pemasangan/penghapusan sudah tersedia di atas. Operasi sistem baru berjalan jika host native mengimplementasikan API NAS v1; backend tersebut belum terhubung. Host tetap wajib memverifikasi ulang tanda tangan, trust store, integritas, dependensi, otorisasi, transaksi, rollback, dan audit. Pembaruan, perbaikan, dan perubahan izin masih dalam tahap berikutnya.</p>
    </div>
  </section>;
}
