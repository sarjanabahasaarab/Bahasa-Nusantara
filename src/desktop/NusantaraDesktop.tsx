import React, { useEffect, useRef, useState } from 'react';
import {
  AppWindow, Search, Folder, Globe, Code2, Terminal, Settings, Bell, Wifi,
  BatteryFull, Volume2, Power, Minus, Square, X, Maximize2, ChevronRight,
  FileText, HardDrive, Monitor, Palette, ShieldCheck, Command, Grid2X2,
  Calculator, Image as ImageIcon, CalendarDays, UserRound, Menu
} from 'lucide-react';
import './NusantaraDesktop.css';
import { LayananPengaturanDesktop, type KapabilitasPengaturan } from './settings/layanan-pengaturan';
import { buatAdapterPengaturanNative } from './settings/adapter-pengaturan-native';
import PusatPengaturan from './PusatPengaturan';
import PengelolaBerkasNative from './PengelolaBerkasNative';
import { bacaInventarisAplikasiNative, type AplikasiTerpasangDesktop } from './settings/layanan-manajemen-aplikasi';
import AplikasiKalkulator from './apps/AplikasiKalkulator';
import AplikasiKalender from './apps/AplikasiKalender';
import AplikasiCatatan from './apps/AplikasiCatatan';
import AplikasiMediaLokal from './apps/AplikasiMediaLokal';
import AplikasiKerja from './apps/AplikasiKerja';

type AppId = 'berkas' | 'peramban' | 'editor' | 'terminal' | 'pengaturan' | 'tentang' | 'kalkulator' | 'foto' | 'dokumen' | 'lembar-kerja' | 'presentasi' | 'kalender' | 'surel' | 'musik' | 'video' | 'desain' | 'toko' | 'bantuan' | 'catatan';
type AppCategory = 'Perkantoran' | 'Internet' | 'Multimedia' | 'Grafik & Desain' | 'Pengembangan' | 'Sistem' | 'Pengaturan' | 'Bantuan';
type DesktopWindow = { id: AppId; title: string; x: number; y: number; width: number; height: number; minimized?: boolean; maximized?: boolean };

const apps: { id: AppId; title: string; subtitle: string; icon: React.ReactNode; color: string; category: AppCategory }[] = [
  { id: 'berkas', title: 'Berkas', subtitle: 'Jelajahi dokumen dan folder', icon: <Folder />, color: 'amber', category: 'Sistem' },
  { id: 'peramban', title: 'Peramban', subtitle: 'Jelajahi internet', icon: <Globe />, color: 'blue', category: 'Internet' },
  { id: 'surel', title: 'Surat', subtitle: 'Kelola pesan dan email', icon: <Bell />, color: 'blue', category: 'Internet' },
  { id: 'editor', title: 'Editor NUSANTARA', subtitle: 'Tulis dan jalankan kode', icon: <Code2 />, color: 'violet', category: 'Pengembangan' },
  { id: 'terminal', title: 'Terminal', subtitle: 'Perintah sistem', icon: <Terminal />, color: 'slate', category: 'Pengembangan' },
  { id: 'dokumen', title: 'Pengolah Kata', subtitle: 'Buat, edit, dan simpan dokumen teks', icon: <FileText />, color: 'blue', category: 'Perkantoran' },
  { id: 'catatan', title: 'Catatan', subtitle: 'Catatan pribadi tersimpan di perangkat', icon: <FileText />, color: 'amber', category: 'Perkantoran' },
  { id: 'lembar-kerja', title: 'Lembar Kerja', subtitle: 'Data, tabel, dan perhitungan', icon: <Grid2X2 />, color: 'green', category: 'Perkantoran' },
  { id: 'presentasi', title: 'Presentasi', subtitle: 'Susun materi presentasi', icon: <AppWindow />, color: 'pink', category: 'Perkantoran' },
  { id: 'kalender', title: 'Kalender', subtitle: 'Agenda dan pengingat', icon: <CalendarDays />, color: 'cyan', category: 'Perkantoran' },
  { id: 'kalkulator', title: 'Kalkulator', subtitle: 'Hitung dengan mudah', icon: <Calculator />, color: 'green', category: 'Perkantoran' },
  { id: 'foto', title: 'Galeri', subtitle: 'Foto dan gambar', icon: <ImageIcon />, color: 'pink', category: 'Multimedia' },
  { id: 'musik', title: 'Pemutar Musik', subtitle: 'Putar koleksi audio', icon: <Volume2 />, color: 'violet', category: 'Multimedia' },
  { id: 'video', title: 'Pemutar Video', subtitle: 'Putar video lokal', icon: <Monitor />, color: 'slate', category: 'Multimedia' },
  { id: 'desain', title: 'Studio Desain', subtitle: 'Alat gambar dan kreativitas', icon: <Palette />, color: 'pink', category: 'Grafik & Desain' },
  { id: 'pengaturan', title: 'Pengaturan', subtitle: 'Personalisasi perangkat', icon: <Settings />, color: 'cyan', category: 'Pengaturan' },
  { id: 'toko', title: 'Toko Aplikasi', subtitle: 'Temukan aplikasi baru', icon: <HardDrive />, color: 'gold', category: 'Sistem' },
  { id: 'tentang', title: 'Tentang NUSANTARA', subtitle: 'Informasi sistem operasi', icon: <ShieldCheck />, color: 'gold', category: 'Bantuan' },
  { id: 'bantuan', title: 'Pusat Bantuan', subtitle: 'Panduan dan pemecahan masalah', icon: <Command />, color: 'blue', category: 'Bantuan' },
];

const initialWindows: DesktopWindow[] = [
  { id: 'berkas', title: 'Berkas', x: 190, y: 105, width: 760, height: 470 },
];

export default function NusantaraDesktop() {
  const [windows, setWindows] = useState<DesktopWindow[]>(initialWindows);
  const [active, setActive] = useState<AppId>('berkas');
  const [startOpen, setStartOpen] = useState(false);
  const [quickOpen, setQuickOpen] = useState(false);
  const [search, setSearch] = useState('');
  const [appCategory, setAppCategory] = useState('Semua');
  const [nativeApplications, setNativeApplications] = useState<AplikasiTerpasangDesktop[]>([]);
  const [nativeInventoryMessage, setNativeInventoryMessage] = useState('Memeriksa layanan host...');
  const [nativeInventoryLoading, setNativeInventoryLoading] = useState(false);
  const [nativeInventoryRefresh, setNativeInventoryRefresh] = useState(0);
  const [clock, setClock] = useState(new Date());
  const [wallpaper, setWallpaper] = useState<'malam' | 'senja' | 'laut'>('malam');
  const [wifiEnabled, setWifiEnabled] = useState(false);
  const [bluetoothEnabled, setBluetoothEnabled] = useState(false);
  const [networkMessage, setNetworkMessage] = useState('Memeriksa layanan jaringan native...');
  const [networkBusy, setNetworkBusy] = useState<'wifi' | 'bluetooth' | null>(null);
  const [soundVolume, setSoundVolume] = useState(65);
  const [screenLockEnabled, setScreenLockEnabled] = useState(true);
  const [notificationsEnabled, setNotificationsEnabled] = useState(true);
  const [displayScale, setDisplayScale] = useState('100%');
  const [userName, setUserName] = useState('Pengguna NUSANTARA');
  const [settingsLoaded, setSettingsLoaded] = useState(false);
  const [nativeCapabilities, setNativeCapabilities] = useState<KapabilitasPengaturan>({});
  const settingsService = useRef(new LayananPengaturanDesktop(buatAdapterPengaturanNative())).current;
  const nativeSettingsAvailable = Object.values(nativeCapabilities).some(Boolean);

  useEffect(() => {
    let aktif = true;
    settingsService.kapabilitas().then(kapabilitas => {
      if (aktif) setNativeCapabilities(kapabilitas);
    });
    return () => { aktif = false; };
  }, [settingsService]);

  useEffect(() => {
    try {
      const saved = window.localStorage.getItem('nusantara-desktop-settings-v1');
      if (!saved) return;
      const value = JSON.parse(saved);
      if (['malam', 'senja', 'laut'].includes(value.wallpaper)) setWallpaper(value.wallpaper);
      if (Number.isFinite(value.soundVolume)) setSoundVolume(Math.max(0, Math.min(100, value.soundVolume)));
      if (typeof value.screenLockEnabled === 'boolean') setScreenLockEnabled(value.screenLockEnabled);
      if (typeof value.notificationsEnabled === 'boolean') setNotificationsEnabled(value.notificationsEnabled);
      if (['90%', '100%', '110%', '125%'].includes(value.displayScale)) setDisplayScale(value.displayScale);
      if (typeof value.userName === 'string' && value.userName.trim()) setUserName(value.userName.slice(0, 40));
    } catch { /* Preferensi rusak diabaikan; gunakan nilai awal. */ }
    finally { setSettingsLoaded(true); }
  }, []);

  useEffect(() => {
    if (!settingsLoaded) return;
    try { window.localStorage.setItem('nusantara-desktop-settings-v1', JSON.stringify({
      wallpaper, soundVolume, screenLockEnabled,
      notificationsEnabled, displayScale, userName
    })); } catch { /* Penyimpanan lokal mungkin tidak tersedia pada mode privat. */ }
  }, [settingsLoaded, wallpaper, soundVolume, screenLockEnabled, notificationsEnabled, displayScale, userName]);
  useEffect(() => {
    let aktif = true;
    setNativeInventoryLoading(true);
    bacaInventarisAplikasiNative().then(hasil => {
      if (!aktif) return;
      setNativeApplications(hasil.berhasil ? hasil.aplikasi : []);
      setNativeInventoryMessage(hasil.berhasil
        ? `${hasil.aplikasi.length} aplikasi terbaca dari host.`
        : (hasil.pesan ?? 'Inventaris aplikasi belum tersedia pada host ini.'));
    }).catch(() => {
      if (aktif) { setNativeApplications([]); setNativeInventoryMessage('Layanan inventaris aplikasi tidak dapat dihubungi.'); }
    }).finally(() => { if (aktif) setNativeInventoryLoading(false); });
    return () => { aktif = false; };
  }, [nativeInventoryRefresh]);

  useEffect(() => {
    let aktif = true;
    const jaringan = window.nusantaraNative?.jaringan;
    if (!jaringan || typeof jaringan.bacaStatus !== 'function' || typeof jaringan.atur !== 'function') {
      setNetworkMessage('Kontrol jaringan nyata tersedia saat desktop dijalankan melalui host Linux native.');
      return () => { aktif = false; };
    }
    jaringan.bacaStatus().then(raw => {
      if (!aktif) return;
      if (!raw || typeof raw !== 'object' || Array.isArray(raw)) { setNetworkMessage('Host tidak memberikan status jaringan yang valid.'); return; }
      const data = raw as Record<string, unknown>;
      let terbaca = false;
      if (typeof data.wifiAktif === 'boolean') { setWifiEnabled(data.wifiAktif); terbaca = true; }
      if (typeof data.bluetoothAktif === 'boolean') { setBluetoothEnabled(data.bluetoothAktif); terbaca = true; }
      setNetworkMessage(terbaca ? 'Status radio dibaca dari perangkat.' : 'Status radio belum tersedia dari host.');
    }).catch(() => { if (aktif) setNetworkMessage('Gagal membaca status radio dari host native.'); });
    return () => { aktif = false; };
  }, []);

  const ubahRadioJaringan = async (fitur: 'wifi' | 'bluetooth') => {
    if (networkBusy) return;
    const jaringan = window.nusantaraNative?.jaringan;
    if (!jaringan || typeof jaringan.atur !== 'function' || typeof jaringan.bacaStatus !== 'function') {
      setNetworkMessage('Kontrol ini memerlukan host desktop native; status pratinjau tidak akan dipalsukan.'); return;
    }
    const sekarang = fitur === 'wifi' ? wifiEnabled : bluetoothEnabled;
    const tujuan = !sekarang;
    setNetworkBusy(fitur); setNetworkMessage('Menunggu konfirmasi keamanan dari host perangkat...');
    try {
      const diterapkan = await jaringan.atur(fitur, tujuan);
      if (diterapkan !== true) {
        const status = await jaringan.bacaStatus();
        if (status && typeof status === 'object') { const data = status as Record<string, unknown>; if (typeof data.wifiAktif === 'boolean') setWifiEnabled(data.wifiAktif); if (typeof data.bluetoothAktif === 'boolean') setBluetoothEnabled(data.bluetoothAktif); }
        setNetworkMessage('Perubahan dibatalkan atau gagal. Status aktual telah diperiksa ulang.'); return;
      }
      const status = await jaringan.bacaStatus();
      if (!status || typeof status !== 'object') { setNetworkMessage('Perintah diterima, tetapi verifikasi status aktual gagal.'); return; }
      const data = status as Record<string, unknown>;
      const kunci = fitur === 'wifi' ? 'wifiAktif' : 'bluetoothAktif';
      if (typeof data.wifiAktif === 'boolean') setWifiEnabled(data.wifiAktif);
      if (typeof data.bluetoothAktif === 'boolean') setBluetoothEnabled(data.bluetoothAktif);
      setNetworkMessage(data[kunci] === tujuan ? (fitur === 'wifi' ? 'Wi-Fi' : 'Bluetooth') + ' berhasil diubah dan diverifikasi.' : 'Status radio tidak sesuai hasil perintah; periksa Pengaturan.');
    } catch { setNetworkMessage('Host native gagal menjalankan perubahan. Periksa status perangkat sebelum mencoba lagi.'); }
    finally { setNetworkBusy(null); }
  };

  const favoriteApps: AppId[] = ['berkas', 'peramban', 'editor', 'terminal', 'pengaturan'];
  const appCategories = ['Semua', 'Favorit', 'Terpasang', 'Perkantoran', 'Internet', 'Multimedia', 'Grafik & Desain', 'Pengembangan', 'Sistem', 'Pengaturan', 'Bantuan'];
  const visibleNativeApps = nativeApplications.filter(app => (app.nama + ' ' + app.versi + ' ' + app.sumber).toLowerCase().includes(search.trim().toLowerCase()));
  const visibleApps = apps.filter(app => {
    if (appCategory === 'Terpasang') return false;
    const matchesSearch = (app.title + ' ' + app.subtitle).toLowerCase().includes(search.trim().toLowerCase());
    const matchesCategory = appCategory === 'Semua' || (appCategory === 'Favorit' ? favoriteApps.includes(app.id) : app.category === appCategory);
    return matchesSearch && matchesCategory;
  });
  const [terminalText, setTerminalText] = useState('Selamat datang di Terminal NUSANTARA.\nKetik “bantuan” untuk melihat perintah.');
  const drag = useRef<{ id: AppId; dx: number; dy: number } | null>(null);

  useEffect(() => {
    const timer = window.setInterval(() => setClock(new Date()), 1000);
    return () => window.clearInterval(timer);
  }, []);

  const openApp = (id: AppId) => {
    const existing = windows.find(w => w.id === id);
    if (existing) {
      setWindows(current => current.map(w => w.id === id ? { ...w, minimized: false } : w));
    } else {
      const app = apps.find(a => a.id === id)!;
      setWindows(current => [...current, { id, title: app.title, x: 220 + current.length * 28, y: 90 + current.length * 24, width: id === 'pengaturan' ? 700 : 740, height: 460 }]);
    }
    setActive(id);
    setStartOpen(false);
    setQuickOpen(false);
  };

  const closeWindow = (id: AppId) => {
    setWindows(current => current.filter(w => w.id !== id));
    const next = windows.filter(w => w.id !== id && !w.minimized).at(-1);
    if (next) setActive(next.id);
  };

  const moveWindow = (event: React.PointerEvent, id: AppId) => {
    const target = event.currentTarget.parentElement as HTMLElement;
    const rect = target.getBoundingClientRect();
    drag.current = { id, dx: event.clientX - rect.left, dy: event.clientY - rect.top };
    (event.currentTarget as HTMLElement).setPointerCapture(event.pointerId);
    setActive(id);
  };

  const onPointerMove = (event: React.PointerEvent) => {
    if (!drag.current) return;
    const { id, dx, dy } = drag.current;
    setWindows(current => current.map(w => w.id === id && !w.maximized ? { ...w, x: Math.max(8, event.clientX - dx), y: Math.max(36, event.clientY - dy) } : w));
  };

  const renderContent = (id: AppId) => {
    switch (id) {
      case 'berkas': return <PengelolaBerkasNative />;
      case 'peramban': return <div className="nd-browser"><div className="nd-browser-home"><div className="nd-mark">N</div><h2>Jelajahi dunia bersama NUSANTARA</h2><p>Masukkan alamat web atau kata kunci. Halaman dibuka melalui browser sistem yang tersedia.</p><form onSubmit={e=>{e.preventDefault();const q=new FormData(e.currentTarget).get('address')?.toString().trim()||'';if(!q)return;const url=/^https?:\/\//i.test(q)?q:/^[a-z0-9.-]+\.[a-z]{2,}(?:\/.*)?$/i.test(q)?'https://'+q:'https://www.google.com/search?q='+encodeURIComponent(q);window.open(url,'_blank','noopener,noreferrer');}}><input name="address" placeholder="Cari di internet atau masukkan alamat" aria-label="Alamat web atau pencarian"/><button type="submit">Buka ↗</button></form><div className="nd-shortcuts"><button onClick={()=>window.open('https://www.google.com','_blank','noopener,noreferrer')}>◎　Pencarian</button><button onClick={()=>window.open('https://news.google.com','_blank','noopener,noreferrer')}>◈　Berita</button><button onClick={()=>openApp('berkas')}>▦　Berkas</button></div></div></div>;
      case 'editor': return <div className="nd-editor"><div className="nd-editor-side">PROYEK<br/><br/>▾ proyek-saya<br/>　▤ utama.nusantara<br/>　▤ catatan.nusantara</div><div className="nd-code"><div className="nd-tab">● utama.nusantara</div><pre>{'program HaloNusantara\n\nmulai\n    tampilkan("Halo, Nusantara!")\nselesai'}</pre><div className="nd-editor-foot">Siap　·　Bahasa NUSANTARA</div></div></div>;
      case 'terminal': return <div className="nd-terminal"><small className="nd-terminal-notice">Eksekusi perintah native belum tersedia. Terminal ini masih berupa pratinjau perintah bantuan.</small><pre>{terminalText}</pre><form onSubmit={e => { e.preventDefault(); const form = e.currentTarget; const input = new FormData(form).get('cmd')?.toString() || ''; setTerminalText(t => t + '\n$ ' + input + '\n' + (input === 'bantuan' ? 'Perintah: bantuan, versi, bersihkan' : input === 'versi' ? 'NUSANTARA OS • Pratinjau desktop' : input === 'bersihkan' ? '' : 'Perintah simulasi diterima.')); form.reset(); }}><span>$</span><input name="cmd" aria-label="Perintah terminal" placeholder="Masukkan perintah..." autoComplete="off" /></form></div>;
      case 'pengaturan': return <PusatPengaturan nativeSettingsAvailable={nativeSettingsAvailable} />;
      case 'tentang': return <div className="nd-about"><div className="nd-about-logo">N</div><h2>NUSANTARA OS</h2><p>Sistem operasi mandiri yang dibangun untuk semua.</p><div className="nd-about-grid"><span>Versi<strong>Pratinjau pengembangan</strong></span><span>Bahasa<strong>Indonesia</strong></span><span>Arsitektur<strong>PC • ARM64</strong></span><span>Lisensi<strong>Apache-2.0</strong></span></div><small>Antarmuka desktop tahap awal — bukan bukti kernel telah menjalankan desktop native.</small></div>;
      case 'kalkulator': return <AplikasiKalkulator />;
      case 'kalender': return <AplikasiKalender />;
      case 'dokumen': case 'catatan': return <AplikasiCatatan />;
      case 'editor': return <AplikasiKerja mode="editor" />;
      case 'lembar-kerja': return <AplikasiKerja mode="spreadsheet" />;
      case 'presentasi': return <AplikasiKerja mode="presentation" />;
      case 'desain': return <AplikasiKerja mode="design" />;
      case 'surel': return <AplikasiKerja mode="mail" />;
      case 'bantuan': return <AplikasiKerja mode="help" />;
      case 'toko': return <AplikasiKerja mode="store" onOpenApp={openApp} />;
      case 'foto': return <AplikasiMediaLokal mode="gambar" />;
      case 'musik': return <AplikasiMediaLokal mode="audio" />;
      case 'video': return <AplikasiMediaLokal mode="video" />;
      default: { const app = apps.find(item => item.id === id); return <div className="nd-simple"><AppWindow size={42}/><h2>{app?.title ?? 'Aplikasi NUSANTARA'}</h2><p>{app?.subtitle ?? 'Aplikasi sistem'}</p><span className="nd-app-preview-note">Katalog dan pintasan aplikasi sudah tersedia. Integrasi layanan aplikasi ini akan ditambahkan bertahap.</span></div>; }
    }
  };

  return <main className={'nusantara-desktop wallpaper-'+wallpaper} onPointerMove={onPointerMove} onPointerUp={()=>{drag.current=null;}}>
    <div className="nd-topbar"><div className="nd-brand"><span className="nd-brand-mark">N</span><b>NUSANTARA</b></div><div className="nd-top-center">Ruang kerja</div><button className="nd-top-action" onClick={()=>setQuickOpen(v=>!v)}><Wifi size={15}/><Volume2 size={15}/><BatteryFull size={17}/><span>{clock.toLocaleTimeString('id-ID',{hour:'2-digit',minute:'2-digit'})}</span></button></div>
    <div className="nd-desktop-icons">{apps.slice(0,5).map(app=><button className="nd-desktop-icon" key={app.id} onDoubleClick={()=>openApp(app.id)} onClick={()=>setActive(app.id)}><span className={'nd-app-icon '+app.color}>{app.icon}</span><small>{app.title}</small></button>)}</div>
    {windows.filter(w=>!w.minimized).map(w=><section key={w.id} className={'nd-window'+(active===w.id?' focused':'')+(w.maximized?' maximized':'')} style={w.maximized?{}:{left:w.x,top:w.y,width:w.width,height:w.height}} onMouseDown={()=>setActive(w.id)}>
      <header className="nd-window-title" onPointerDown={e=>moveWindow(e,w.id)}><div className="nd-window-app">{apps.find(a=>a.id===w.id)?.icon}<b>{w.title}</b></div><div className="nd-window-controls"><button aria-label="Minimalkan" onClick={()=>setWindows(cur=>cur.map(x=>x.id===w.id?{...x,minimized:true}:x))}><Minus size={14}/></button><button aria-label="Maksimalkan" onClick={()=>setWindows(cur=>cur.map(x=>x.id===w.id?{...x,maximized:!x.maximized}:x))}><Square size={12}/></button><button aria-label="Tutup" onClick={()=>closeWindow(w.id)}><X size={15}/></button></div></header>
      <div className="nd-window-content">{renderContent(w.id)}</div>
    </section>)}
    {quickOpen&&<div className="nd-quick"><h3>Pengaturan cepat</h3><div className="nd-quick-grid"><button disabled={networkBusy!==null || !window.nusantaraNative?.jaringan?.atur} onClick={()=>void ubahRadioJaringan('wifi')}><Wifi/> Wi-Fi {networkBusy==='wifi'?'Memproses…':wifiEnabled?'Aktif':'Mati'}</button><button disabled={networkBusy!==null || !window.nusantaraNative?.jaringan?.atur} onClick={()=>void ubahRadioJaringan('bluetooth')}><Monitor/> Bluetooth {networkBusy==='bluetooth'?'Memproses…':bluetoothEnabled?'Aktif':'Mati'}</button><button onClick={()=>openApp('pengaturan')}><Volume2/> Suara</button><button onClick={()=>openApp('pengaturan')}><BatteryFull/> Status perangkat</button><button onClick={()=>openApp('pengaturan')}><Settings/> Pengaturan</button></div><p role="status">{networkMessage}</p></div>}
    {startOpen&&<section className="nd-start"><div className="nd-start-head"><div className="nd-user"><span className="nd-user-avatar">N</span><div><b>{userName||'Pengguna NUSANTARA'}</b><small>Akun lokal · Menu aplikasi</small></div></div><button onClick={()=>setStartOpen(false)} aria-label="Tutup menu"><X size={16}/></button></div><label className="nd-search"><Search size={17}/><input value={search} onChange={e=>setSearch(e.target.value)} placeholder="Cari aplikasi..."/></label><div className="nd-start-body"><aside className="nd-start-categories" aria-label="Kategori aplikasi">{appCategories.map(category=><button key={category} className={appCategory===category?'selected':''} onClick={()=>setAppCategory(category)}>{category}</button>)}</aside><div className="nd-start-results"><div className="nd-start-label">{appCategory==='Semua'?'Semua aplikasi':appCategory} <span>{appCategory==='Terpasang'?visibleNativeApps.length:visibleApps.length} aplikasi</span></div>{appCategory==='Terpasang'?<><div className="nd-native-app-toolbar"><span>{nativeInventoryMessage}</span><button onClick={()=>setNativeInventoryRefresh(value=>value+1)} disabled={nativeInventoryLoading}>{nativeInventoryLoading?'Memuat...':'Muat ulang'}</button></div><div className="nd-native-app-list">{visibleNativeApps.map(app=><article className="nd-native-app-item" key={app.id}><span className="nd-app-icon slate"><HardDrive/></span><span><b>{app.nama}</b><small>{app.versi || 'Versi tidak diketahui'} · {app.sumber}</small></span><em>{app.status==='sehat'?'Sehat':app.status==='perlu-perhatian'?'Perlu perhatian':'Status belum diketahui'}</em></article>)}</div>{!nativeInventoryLoading&&visibleNativeApps.length===0&&<p className="nd-empty-apps">{nativeInventoryMessage}</p>}<p className="nd-native-app-note">Daftar ini hanya membaca metadata instalasi. Peluncuran aplikasi pihak ketiga belum diaktifkan karena host belum menyediakan kontrak launch yang tervalidasi.</p></>:<><div className="nd-app-grid">{visibleApps.map(app=><button key={app.id} onClick={()=>openApp(app.id)} title={app.subtitle}><span className={'nd-app-icon '+app.color}>{app.icon}</span><small>{app.title}</small></button>)}</div>{visibleApps.length===0&&<p className="nd-empty-apps">Tidak ada aplikasi yang cocok dengan pencarian.</p>}</>}</div></div><div className="nd-start-bottom"><span>◉　NUSANTARA OS</span><button aria-label="Status daya dan perangkat" onClick={()=>{setStartOpen(false);setQuickOpen(true);}}><Power size={17}/></button></div></section>}
    <nav className="nd-dock"><button className={'nd-dock-launcher'+(startOpen?' selected':'')} onClick={()=>setStartOpen(v=>!v)} aria-label="Menu utama"><Grid2X2 size={21}/></button><div className="nd-dock-divider"/>{apps.slice(0,7).map(app=><button key={app.id} className={'nd-dock-app'+(windows.some(w=>w.id===app.id&&!w.minimized)?' running':'')} onClick={()=>openApp(app.id)} title={app.title}><span className={'nd-app-icon '+app.color}>{app.icon}</span></button>)}<div className="nd-dock-spacer"/><button className="nd-dock-notify" onClick={()=>setQuickOpen(v=>!v)} aria-label="Notifikasi"><Bell size={18}/></button></nav>
    <div className="nd-desktop-hint">Klik dua kali ikon untuk membuka aplikasi</div>
  </main>;
}
