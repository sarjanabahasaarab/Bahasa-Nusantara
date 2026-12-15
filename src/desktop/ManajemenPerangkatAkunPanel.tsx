import React, { useCallback, useEffect, useState } from 'react';
import { Laptop, Smartphone, RefreshCw, ShieldAlert, ShieldCheck, LogOut } from 'lucide-react';
import type { JembatanKeamananPerangkatV1 } from './settings/kontrak-host-native';

type Perangkat = {
  idPerangkat: string; namaPerangkat: string; platform: string;
  versiAplikasi?: string; dibuatPada: number; terakhirAktifPada: number;
  kedaluwarsaPada: number; perangkatSaatIni: boolean;
};
const waktu = (value: number) => Number.isFinite(value)
  ? new Date(value).toLocaleString('id-ID', { dateStyle: 'medium', timeStyle: 'short' })
  : 'Tidak diketahui';
const labelPlatform: Record<string, string> = {
  nusantara: 'NUSANTARA OS', android: 'Android', ios: 'iOS', windows: 'Windows',
  macos: 'macOS', linux: 'Linux', web: 'Web', lainnya: 'Lainnya',
};
function bridge(): JembatanKeamananPerangkatV1 | undefined {
  if (typeof window === 'undefined') return undefined;
  const value = window.nusantaraNative?.keamanan;
  return value && typeof value.daftar === 'function' &&
    typeof value.cabutPerangkat === 'function' &&
    typeof value.cabutPerangkatLain === 'function' ? value : undefined;
}
function validasiDaftar(value: unknown): Perangkat[] | undefined {
  if (!value || typeof value !== 'object') return undefined;
  const data = value as { berhasil?: unknown; perangkat?: unknown };
  if (data.berhasil !== true || !Array.isArray(data.perangkat)) return undefined;
  return data.perangkat.filter((item): item is Perangkat =>
    !!item && typeof item === 'object' &&
    typeof item.idPerangkat === 'string' && /^[A-Za-z0-9._-]{1,128}$/.test(item.idPerangkat) &&
    typeof item.namaPerangkat === 'string' && typeof item.platform === 'string' &&
    Number.isSafeInteger(item.terakhirAktifPada) && Number.isSafeInteger(item.dibuatPada) &&
    Number.isSafeInteger(item.kedaluwarsaPada) && typeof item.perangkatSaatIni === 'boolean'
  );
}
export default function ManajemenPerangkatAkunPanel() {
  const [perangkat, setPerangkat] = useState<Perangkat[]>([]);
  const [pesan, setPesan] = useState('Memeriksa sesi perangkat…');
  const [memuat, setMemuat] = useState(true);
  const [aksi, setAksi] = useState<string | null>(null);
  const muat = useCallback(async () => {
    setMemuat(true);
    const api = bridge();
    if (!api) {
      setPerangkat([]);
      setPesan('Host belum menyediakan layanan keamanan perangkat. Panel tetap baca-saja.');
      setMemuat(false);
      return;
    }
    try {
      const hasil = await api.daftar();
      const daftar = validasiDaftar(hasil);
      setPerangkat(daftar ?? []);
      setPesan(daftar ? 'Daftar perangkat berasal dari sesi akun yang diverifikasi host.' :
        'Daftar perangkat tidak tersedia atau respons host tidak sesuai kontrak.');
    } catch {
      setPerangkat([]);
      setPesan('Gagal memuat perangkat. Status keamanan tidak diasumsikan aman.');
    }
    setMemuat(false);
  }, []);
  useEffect(() => { void muat(); }, [muat]);

  const cabut = async (id: string) => {
    const api = bridge();
    if (!api || !window.confirm('Cabut akses perangkat ini? Sesi yang berhasil dicabut akan diputus.')) return;
    setAksi(id);
    try {
      const hasil = await api.cabutPerangkat(id) as { berhasil?: boolean; dicabut?: number; gagal?: number; pesan?: string };
      setPesan(hasil?.berhasil ? 'Akses perangkat berhasil dicabut.' :
        hasil?.pesan || 'Pencabutan gagal; periksa kembali status sesi.');
      await muat();
    } catch { setPesan('Pencabutan gagal. Periksa kembali status sesi.'); }
    setAksi(null);
  };
  const cabutLain = async () => {
    const api = bridge();
    if (!api || !window.confirm('Cabut semua sesi pada perangkat lain? Sesi yang sedang digunakan akan dipertahankan.')) return;
    setAksi('lain');
    try {
      const hasil = await api.cabutPerangkatLain() as { berhasil?: boolean; dicabut?: number; gagal?: number; pesan?: string };
      setPesan(hasil?.berhasil ? `Akses ${hasil.dicabut ?? 0} sesi perangkat lain berhasil dicabut.` :
        hasil?.pesan || 'Sebagian sesi gagal dicabut; periksa kembali.');
      await muat();
    } catch { setPesan('Pencabutan perangkat lain gagal.'); }
    setAksi(null);
  };

  return <section className="nsp-device-sessions" aria-label="Perangkat yang masuk ke akun">
    <header><div><h4><ShieldCheck size={15}/> Perangkat dan sesi akun</h4>
      <p>Periksa perangkat yang terhubung dan cabut akses yang tidak dikenal.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat || aksi !== null}><RefreshCw size={13}/>{memuat ? 'Memuat…' : 'Muat ulang'}</button>
    </header>
    <p className="nsp-device-sessions-status" role="status">{pesan}</p>
    <div className="nsp-device-sessions-list">
      {perangkat.map(item => <article key={item.idPerangkat}>
        <span className="nsp-device-sessions-icon">{item.platform === 'android' || item.platform === 'ios' ? <Smartphone size={18}/> : <Laptop size={18}/>}</span>
        <div className="nsp-device-sessions-copy">
          <b>{item.namaPerangkat} {item.perangkatSaatIni && <small className="current">Perangkat ini</small>}</b>
          <small>{labelPlatform[item.platform] ?? 'Platform tidak dikenal'}{item.versiAplikasi ? ' · '+item.versiAplikasi : ''}</small>
          <small>Aktif terakhir: {waktu(item.terakhirAktifPada)}</small>
        </div>
        <button type="button" onClick={() => void cabut(item.idPerangkat)}
          disabled={aksi !== null || memuat} aria-label={'Cabut akses '+item.namaPerangkat}>
          <LogOut size={13}/>{aksi === item.idPerangkat ? 'Memproses…' : 'Cabut'}
        </button>
      </article>)}
      {!memuat && perangkat.length === 0 && <p className="nsp-device-sessions-empty">Belum ada data perangkat atau layanan host belum terhubung.</p>}
    </div>
    <button className="nsp-device-sessions-revoke" type="button" onClick={() => void cabutLain()}
      disabled={!bridge() || memuat || aksi !== null || perangkat.filter(x => !x.perangkatSaatIni).length === 0}>
      <ShieldAlert size={14}/>{aksi === 'lain' ? 'Memproses…' : 'Cabut semua perangkat lain'}
    </button>
    <p className="nsp-device-sessions-note">ID sesi dan identitas akun tidak ditampilkan ke antarmuka. Pencabutan harus dikonfirmasi oleh layanan autentikasi host; jika gagal, catatan sesi tidak dianggap berhasil dicabut.</p>
  </section>;
}
