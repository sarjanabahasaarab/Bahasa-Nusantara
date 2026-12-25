import React, { useMemo, useState } from 'react';
import {
  Activity, AppWindow, BatteryCharging, BookOpen, Cpu, Globe, HardDrive,
  Monitor, Palette, RefreshCw, Search, ShieldCheck, Users, Volume2, Wifi, Wrench,
} from 'lucide-react';
import { KATALOG_PENGATURAN, cariModulPengaturanGlobal, hitungCakupanPengaturan } from './settings/katalog-pengaturan';
import ManajemenAplikasiPengaturan from './ManajemenAplikasiPengaturan';
import PengaturanTentangSistem from './PengaturanTentangSistem';
import PengaturanJaringan from './PengaturanJaringan';
import ManajemenPerangkatKeras from './ManajemenPerangkatKeras';
import ManajemenPerangkatLunak from './ManajemenPerangkatLunak';
import ManajemenIzinAplikasi from './ManajemenIzinAplikasi';
import AplikasiBawaanPengaturan from './AplikasiBawaanPengaturan';
import PanelPengaturanNative from './PanelPengaturanNative';
import RiwayatAktivitasNAS from './RiwayatAktivitasNAS';
import StatusKeamananPerangkatPanel from './StatusKeamananPerangkatPanel';
import PusatKeamananTerpaduPanel from './PusatKeamananTerpaduPanel';
import './PusatPengaturan.css';

const ikonKategori: Record<string, React.ReactNode> = {
  monitor: <Monitor />, palette: <Palette />, 'app-window': <AppWindow />,
  tool: <Wrench />, cpu: <Cpu />, wifi: <Wifi />, 'shield-check': <ShieldCheck />,
  users: <Users />, 'hard-drive': <HardDrive />, 'battery-charging': <BatteryCharging />,
  activity: <Activity />, 'refresh-cw': <RefreshCw />, globe: <Globe />,
  'volume-2': <Volume2 />, 'book-open': <BookOpen />,
};

function isiModulPengaturan(id: string): React.ReactNode | undefined {
  switch (id) {
    case 'tentang-sistem': return <PengaturanTentangSistem />;
    case 'koneksi': return <PengaturanJaringan />;
    case 'aplikasi-terpasang': return <ManajemenAplikasiPengaturan />;
    case 'izin-aplikasi': return <ManajemenIzinAplikasi />;
    case 'aplikasi-bawaan': return <AplikasiBawaanPengaturan />;
    case 'inventaris-perangkat':
    case 'perangkat-terhubung': return <ManajemenPerangkatKeras />;
    case 'manajemen-perangkat-lunak': return <ManajemenPerangkatLunak />;
    case 'layanan': return <ManajemenPerangkatLunak tampilan="layanan" />;
    case 'pusat-keamanan': return <><PusatKeamananTerpaduPanel /><StatusKeamananPerangkatPanel /><RiwayatAktivitasNAS /></>;
    case 'sesi-keamanan':
    case 'profil':
    case 'volume-ui':
    case 'skala-layar':
    case 'kecerahan-layar': return <PanelPengaturanNative modulId={id} />;
    default: return undefined;
  }
}

export default function PusatPengaturan({ nativeSettingsAvailable = false }: { nativeSettingsAvailable?: boolean }) {
  const [kategoriAktif, setKategoriAktif] = useState(KATALOG_PENGATURAN[0].id);
  const [modulAktif, setModulAktif] = useState(KATALOG_PENGATURAN[0].modul[0].id);
  const [pencarian, setPencarian] = useState('');
  const [hanyaTersedia, setHanyaTersedia] = useState(false);
  const ringkasan = useMemo(() => hitungCakupanPengaturan(), []);
  const kata = pencarian.trim().toLocaleLowerCase('id-ID');

  const kategoriTerlihat = useMemo(() => KATALOG_PENGATURAN.map(kategori => ({
    ...kategori,
    modul: kategori.modul.filter(modul =>
      !kata || [modul.nama, modul.ringkasan, ...modul.fitur, kategori.nama]
        .join(' ').toLocaleLowerCase('id-ID').includes(kata)) &&
      (!hanyaTersedia || modul.statusAwal === 'bertahap')
    ),
  })).filter(kategori => !kata || kategori.nama.toLocaleLowerCase('id-ID').includes(kata) || kategori.modul.length > 0), [kata, hanyaTersedia]);

  const kategori = KATALOG_PENGATURAN.find(item => item.id === kategoriAktif) ?? KATALOG_PENGATURAN[0];
  const hasilGlobal = useMemo(() => cariModulPengaturanGlobal(pencarian).filter(hasil => !hanyaTersedia || hasil.modul.statusAwal === 'bertahap'), [pencarian, hanyaTersedia]);
  const modulTerlihat = kata
    ? hasilGlobal.filter(hasil => hasil.kategoriId === kategoriAktif).map(hasil => hasil.modul)
    : kategori.modul.filter(item => !hanyaTersedia || item.statusAwal === 'bertahap');
  const modul = kata
    ? hasilGlobal.find(hasil => hasil.modul.id === modulAktif)?.modul ?? hasilGlobal[0]?.modul
    : [...kategori.modul, ...KATALOG_PENGATURAN.flatMap(item => item.modul)]
      .find(item => item.id === modulAktif) ?? kategori.modul[0];
  const pilihKategori = (id: string) => {
    const tujuan = KATALOG_PENGATURAN.find(item => item.id === id);
    if (!tujuan) return;
    setKategoriAktif(id);
    setModulAktif(tujuan.modul[0]?.id ?? '');
  };
  const pilihModul = (id: string) => setModulAktif(id);
  const pilihHasilGlobal = (kategoriId: string, modulId: string) => {
    setKategoriAktif(kategoriId);
    setModulAktif(modulId);
  };
  const panelAktif = modul ? isiModulPengaturan(modul.id) : undefined;

  return <div className="nsp-root">
    <header className="nsp-header">
      <div className="nsp-heading"><span className="nsp-logo">N</span><div><h2>Pengaturan</h2><p>Pusat kendali seluruh sistem NUSANTARA OS</p></div></div>
      <label className="nsp-search"><Search size={17}/><input value={pencarian} onChange={e => setPencarian(e.target.value)} placeholder="Cari aplikasi, DNS, driver, keamanan..." aria-label="Cari pengaturan"/></label>
    </header>
    <div className={'nsp-native-banner'+(nativeSettingsAvailable ? ' available' : '')} role="status"><b>{nativeSettingsAvailable ? 'Layanan native terdeteksi' : 'Layanan native belum tersedia'}</b><span>{nativeSettingsAvailable ? 'Kapabilitas layanan terdeteksi; dukungan tiap modul tetap diperiksa secara terpisah.' : 'Halaman ini menampilkan katalog dan status implementasi. Kontrol perangkat keras belum diaktifkan tanpa backend yang sesuai.'}</span></div>
    <div className="nsp-summary">
      <span><b>{ringkasan.kategori}</b> kategori</span>
      <span><b>{ringkasan.modul}</b> modul terdaftar</span>
      <span><b>{ringkasan.bertahap}</b> tersedia bertahap</span>
      <span><b>{ringkasan.direncanakan}</b> dalam roadmap</span>
    </div>
    <div className="nsp-layout">
      <nav className="nsp-categories" aria-label="Kategori Pengaturan">
        <div className="nsp-filter-row"><button type="button" className={!hanyaTersedia ? 'active' : ''} onClick={() => setHanyaTersedia(false)}>Semua</button><button type="button" className={hanyaTersedia ? 'active' : ''} onClick={() => setHanyaTersedia(true)}>Ada integrasi</button></div>
        <div className="nsp-filter-row"><button type="button" className={!hanyaTersedia ? 'active' : ''} onClick={() => setHanyaTersedia(false)}>Semua</button><button type="button" className={hanyaTersedia ? 'active' : ''} onClick={() => setHanyaTersedia(true)}>Ada integrasi</button></div>
        {kategoriTerlihat.map(item => <button key={item.id} className={kategoriAktif === item.id ? 'active' : ''} onClick={() => pilihKategori(item.id)}>
          <span className="nsp-category-icon">{ikonKategori[item.ikon] ?? <Monitor size={18}/>}</span>
          <span className="nsp-category-name">{item.nama}</span>
          <small>{item.modul.length}</small>
        </button>)}
        {kategoriTerlihat.length === 0 && <p className="nsp-empty">Tidak ada kategori yang cocok.</p>}
      </nav>
      <section className="nsp-content">
        <div className="nsp-category-heading"><div><h3>{kategori.nama}</h3><p>{kategori.ringkasan}</p></div><span>{kategori.modul.length} modul</span></div>
        <div className="nsp-modules">
          {kata ? hasilGlobal.map(hasil => <button key={hasil.modul.id} className={'nsp-module'+(modulAktif === hasil.modul.id ? ' selected' : '')} onClick={() => pilihHasilGlobal(hasil.kategoriId, hasil.modul.id)}>
            <span className="nsp-module-copy"><b>{hasil.modul.nama}</b><small>{hasil.kategoriNama} · {hasil.modul.ringkasan}</small></span>
            <span className={'nsp-status '+(hasil.modul.statusAwal === 'bertahap' ? 'partial' : 'planned')}>{hasil.modul.statusAwal === 'bertahap' ? 'Ada integrasi' : 'Belum tersedia'}</span>
          </button>) : modulTerlihat.map(item => <button key={item.id} className={'nsp-module'+(modulAktif === item.id ? ' selected' : '')} onClick={() => pilihModul(item.id)}>
            <span className="nsp-module-copy"><b>{item.nama}</b><small>{item.ringkasan}</small></span>
            <span className={'nsp-status '+(item.statusAwal === 'bertahap' ? 'partial' : 'planned')}>{item.statusAwal === 'bertahap' ? 'Bertahap' : 'Roadmap'}</span>
          </button>)}
          {kata && hasilGlobal.length === 0 && <p className="nsp-empty">Tidak ada modul yang cocok di seluruh Pengaturan.</p>}
          {!kata && modulTerlihat.length === 0 && <p className="nsp-empty">Tidak ada modul yang cocok di kategori ini.</p>}
        </div>

        {modul ? panelAktif ?? <article className="nsp-module-detail">
          <div className="nsp-detail-title"><div><small>Rincian modul</small><h3>{modul.nama}</h3></div><span className={'nsp-status '+(modul.statusAwal === 'bertahap' ? 'partial' : 'planned')}>{modul.statusAwal === 'bertahap' ? 'Integrasi parsial' : 'Belum tersedia'}</span></div>
          <p>{modul.ringkasan}</p>
          <h4>Cakupan fitur</h4>
          <ul>{modul.fitur.map(fitur => <li key={fitur}>{fitur}</li>)}</ul>
          <div className="nsp-notice">{modul.statusAwal === 'bertahap'
            ? 'Sebagian preferensi atau antarmuka sudah tersedia. Integrasi native akan ditampilkan sesuai kapabilitas layanan yang benar-benar terdeteksi.'
            : 'Modul sudah masuk katalog pusat Pengaturan, tetapi layanan operasionalnya belum diaktifkan. Tidak ada perubahan perangkat yang diklaim berhasil dari halaman ini.'}</div>
        </article> : <p className="nsp-empty">Pilih modul pengaturan untuk melihat rinciannya.</p>}
      </section>
    </div>
  </div>;
}
