import React, { useCallback, useEffect, useRef, useState } from 'react';
import { RefreshCw, Package, ShieldCheck, AlertTriangle } from 'lucide-react';
import { bacaInventarisAplikasiNative, type AplikasiTerpasangDesktop } from './settings/layanan-manajemen-aplikasi';
import OperasiPaketNAS from './OperasiPaketNAS';
import StatusAdapterAplikasiTerpadu from './StatusAdapterAplikasiTerpadu';
import { bacaKesiapanHostNASDesktop, type KesiapanHostNASDesktop } from './settings/layanan-operasi-nas';
import { klasifikasikanAplikasiLintasPlatform, labelPlatformAplikasi, type PlatformAsalAplikasi } from './settings/katalog-aplikasi-lintas-platform';

function ukuran(byte: number | null): string {
  if (byte === null) return 'Tidak dilaporkan';
  if (byte < 1024) return byte + ' B';
  const unit = ['KiB', 'MiB', 'GiB', 'TiB']; let nilai = byte / 1024; let indeks = 0;
  while (nilai >= 1024 && indeks < unit.length - 1) { nilai /= 1024; indeks++; }
  return nilai.toLocaleString('id-ID', { maximumFractionDigits: 1 }) + ' ' + unit[indeks];
}
type SumberFilter = 'semua' | 'dpkg' | 'flatpak' | 'snap' | 'appimage' | 'lainnya';
type PlatformFilter = 'semua' | PlatformAsalAplikasi;
const PLATFORM_FILTER: Array<{ id: PlatformFilter; nama: string }> = [
  { id: 'semua', nama: 'Semua platform' }, { id: 'linux', nama: 'Linux' },
  { id: 'windows', nama: 'Windows' }, { id: 'macos', nama: 'macOS' },
  { id: 'android', nama: 'Android' }, { id: 'nusantara', nama: 'NUSANTARA OS' },
  { id: 'tidak-diketahui', nama: 'Tidak diketahui' },
];
function kelompokPlatform(item: AplikasiTerpasangDesktop): PlatformAsalAplikasi {
  return klasifikasikanAplikasiLintasPlatform(item).platformAsal;
}
const SUMBER_FILTER: Array<{ id: SumberFilter; nama: string }> = [
  { id: 'semua', nama: 'Semua sumber' }, { id: 'dpkg', nama: 'Paket Debian' },
  { id: 'flatpak', nama: 'Flatpak' }, { id: 'snap', nama: 'Snap' },
  { id: 'appimage', nama: 'AppImage' }, { id: 'lainnya', nama: 'Lainnya' },
];
function kelompokSumber(item: AplikasiTerpasangDesktop): Exclude<SumberFilter, 'semua'> {
  const id = item.id.toLocaleLowerCase('en-US');
  const sumber = item.sumber.toLocaleLowerCase('id-ID');
  if (id.startsWith('linux.dpkg.') || sumber.includes('dpkg') || sumber.includes('debian')) return 'dpkg';
  if (id.startsWith('linux.flatpak.') || sumber.includes('flatpak')) return 'flatpak';
  if (id.startsWith('linux.snap.') || sumber.includes('snap')) return 'snap';
  if (id.startsWith('linux.appimage.') || sumber.includes('appimage')) return 'appimage';
  return 'lainnya';
}
export default function ManajemenAplikasiPengaturan() {
  const [aplikasi, setAplikasi] = useState<AplikasiTerpasangDesktop[]>([]);
  const [pesan, setPesan] = useState('Inventaris belum dimuat.');
  const [tersedia, setTersedia] = useState(false);
  const [memuat, setMemuat] = useState(false);
  const [pencarian, setPencarian] = useState('');
  const [sumberAktif, setSumberAktif] = useState<SumberFilter>('semua');
  const [platformAktif, setPlatformAktif] = useState<PlatformFilter>('semua');
  const [kesiapanNAS, setKesiapanNAS] = useState<KesiapanHostNASDesktop>({ tersedia: false, pesan: 'Memeriksa kesiapan keamanan host…', alasan: [] });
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
  useEffect(() => { let aktif = true; void bacaKesiapanHostNASDesktop().then(hasil => { if (aktif) setKesiapanNAS(hasil); }); return () => { aktif = false; }; }, []);
  const hitungSumber = SUMBER_FILTER.reduce((hasil, sumber) => {
    hasil[sumber.id] = sumber.id === 'semua' ? aplikasi.length
      : aplikasi.filter(item => kelompokSumber(item) === sumber.id).length;
    return hasil;
  }, {} as Record<SumberFilter, number>);
  const hitungPlatform = PLATFORM_FILTER.reduce((hasil, platform) => {
    hasil[platform.id] = platform.id === 'semua' ? aplikasi.length
      : aplikasi.filter(item => kelompokPlatform(item) === platform.id).length;
    return hasil;
  }, {} as Record<PlatformFilter, number>);
  const terlihat = aplikasi.filter(item => {
    const cocokPencarian = [item.nama, item.id, item.versi, item.sumber].join(' ')
      .toLocaleLowerCase('id-ID').includes(pencarian.trim().toLocaleLowerCase('id-ID'));
    return cocokPencarian
      && (sumberAktif === 'semua' || kelompokSumber(item) === sumberAktif)
      && (platformAktif === 'semua' || kelompokPlatform(item) === platformAktif);
  });
  return <section className="nsp-app-manager" aria-label="Manajemen aplikasi">
    <header className="nsp-app-toolbar">
      <div><h3>Aplikasi terpasang</h3><p>Inventaris hanya ditampilkan jika dibaca dari layanan host yang tervalidasi.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={15}/> {memuat ? 'Memuat…' : 'Muat ulang'}</button>
    </header>
    <input className="nsp-app-filter" value={pencarian} onChange={event => setPencarian(event.target.value)} placeholder="Cari nama, ID, versi, atau sumber aplikasi" aria-label="Cari aplikasi terpasang"/>
    {tersedia && <div className="nsp-app-sources" role="group" aria-label="Saring berdasarkan sumber aplikasi">
      {SUMBER_FILTER.map(sumber => <button key={sumber.id} type="button"
        className={'nsp-app-source' + (sumberAktif === sumber.id ? ' active' : '')}
        aria-pressed={sumberAktif === sumber.id} onClick={() => setSumberAktif(sumber.id)}>
        <span>{sumber.nama}</span><b>{hitungSumber[sumber.id]}</b>
      </button>)}
    </div>}
    {tersedia && <div className="nsp-app-platform-filters" role="group" aria-label="Saring berdasarkan platform asal">
      {PLATFORM_FILTER.map(platform => <button key={platform.id} type="button"
        className={'nsp-app-platform-filter' + (platformAktif === platform.id ? ' active' : '')}
        aria-pressed={platformAktif === platform.id} onClick={() => setPlatformAktif(platform.id)}>
        <span>{platform.nama}</span><b>{hitungPlatform[platform.id]}</b>
      </button>)}
    </div>}
    <div className={'nsp-app-status' + (tersedia ? ' ready' : '')} role="status">
      {tersedia ? <ShieldCheck size={17}/> : <AlertTriangle size={17}/>}<span>{pesan}</span>
    </div>
    {tersedia && <div className="nsp-app-count" aria-live="polite">Menampilkan {terlihat.length} dari {aplikasi.length} aplikasi · {SUMBER_FILTER.find(item => item.id === sumberAktif)?.nama} · {PLATFORM_FILTER.find(item => item.id === platformAktif)?.nama}</div>}
    {tersedia && terlihat.length > 0 && <div className="nsp-app-list">{terlihat.map(item => <article className="nsp-app-item" key={item.id}>
      <span className="nsp-app-icon"><Package size={20}/></span>
      <div className="nsp-app-main"><b>{item.nama}</b><small>{item.id} · Versi {item.versi}</small><div className="nsp-app-platform-meta"><span className={'nsp-app-platform-badge platform-' + klasifikasikanAplikasiLintasPlatform(item).platformAsal}>{labelPlatformAplikasi(klasifikasikanAplikasiLintasPlatform(item).platformAsal)}</span><span>Format: {klasifikasikanAplikasiLintasPlatform(item).formatPaket.toUpperCase()}</span><span>{klasifikasikanAplikasiLintasPlatform(item).kesiapanRuntime === 'native-host' ? 'Runtime host' : klasifikasikanAplikasiLintasPlatform(item).kesiapanRuntime === 'runtime-kompatibilitas' ? 'Runtime kompatibilitas' : klasifikasikanAplikasiLintasPlatform(item).kesiapanRuntime === 'runtime-belum-tersedia' ? 'Runtime belum tersedia' : 'Runtime tidak diketahui'}</span></div><small>Sumber: {item.sumber} · Ukuran: {ukuran(item.ukuranByte)}</small>
        {item.izin.length > 0 && <small>Izin: {item.izin.join(', ')}</small>}</div>
      <span className={'nsp-app-health ' + item.status}>{item.status === 'sehat' ? 'Sehat' : item.status === 'perlu-perhatian' ? 'Perlu perhatian' : 'Tidak diketahui'}</span>
    </article>)}</div>}
    {tersedia && terlihat.length === 0 && <p className="nsp-empty">Tidak ada aplikasi yang cocok dengan pencarian.</p>}
    <StatusAdapterAplikasiTerpadu />
    {kesiapanNAS.tersedia
      ? <OperasiPaketNAS aplikasi={aplikasi} onComplete={() => void muat()} />
      : <section className="nsp-nas-locked" aria-labelledby="nsp-nas-locked-title">
          <header><ShieldCheck size={18}/><div><b id="nsp-nas-locked-title">Pemasangan dan penghapusan .NAS dikunci</b><p>{kesiapanNAS.pesan}</p></div></header>
          {kesiapanNAS.alasan.length > 0 && <ul>{kesiapanNAS.alasan.map((alasan, indeks) => <li key={indeks}>{alasan}</li>)}</ul>}
          <small>Fitur akan dibuka hanya setelah host native menyediakan mesin paket, dialog pemilih tepercaya, otorisasi administrator, direktori aplikasi dan trust store terlindungi, serta audit persisten yang lolos pemeriksaan.</small>
        </section>}
  </section>;
}
