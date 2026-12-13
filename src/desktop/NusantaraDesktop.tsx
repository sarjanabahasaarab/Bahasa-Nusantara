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

type AppId = 'berkas' | 'peramban' | 'editor' | 'terminal' | 'pengaturan' | 'tentang' | 'kalkulator' | 'foto';
type DesktopWindow = { id: AppId; title: string; x: number; y: number; width: number; height: number; minimized?: boolean; maximized?: boolean };

const apps: { id: AppId; title: string; subtitle: string; icon: React.ReactNode; color: string }[] = [
  { id: 'berkas', title: 'Berkas', subtitle: 'Jelajahi dokumen dan folder', icon: <Folder />, color: 'amber' },
  { id: 'peramban', title: 'Peramban', subtitle: 'Jelajahi internet', icon: <Globe />, color: 'blue' },
  { id: 'editor', title: 'Editor NUSANTARA', subtitle: 'Tulis dan jalankan kode', icon: <Code2 />, color: 'violet' },
  { id: 'terminal', title: 'Terminal', subtitle: 'Perintah sistem', icon: <Terminal />, color: 'slate' },
  { id: 'pengaturan', title: 'Pengaturan', subtitle: 'Personalisasi perangkat', icon: <Settings />, color: 'cyan' },
  { id: 'kalkulator', title: 'Kalkulator', subtitle: 'Hitung dengan mudah', icon: <Calculator />, color: 'green' },
  { id: 'foto', title: 'Galeri', subtitle: 'Foto dan gambar', icon: <ImageIcon />, color: 'pink' },
  { id: 'tentang', title: 'Tentang NUSANTARA', subtitle: 'Informasi sistem operasi', icon: <Monitor />, color: 'gold' },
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
  const [clock, setClock] = useState(new Date());
  const [wallpaper, setWallpaper] = useState<'malam' | 'senja' | 'laut'>('malam');
  const [settingsSection, setSettingsSection] = useState<'tampilan' | 'jaringan' | 'suara' | 'keamanan' | 'akun'>('tampilan');
  const [wifiEnabled, setWifiEnabled] = useState(false);
  const [bluetoothEnabled, setBluetoothEnabled] = useState(false);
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
      if (typeof value.wifiEnabled === 'boolean') setWifiEnabled(value.wifiEnabled);
      if (typeof value.bluetoothEnabled === 'boolean') setBluetoothEnabled(value.bluetoothEnabled);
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
      wallpaper, wifiEnabled, bluetoothEnabled, soundVolume, screenLockEnabled,
      notificationsEnabled, displayScale, userName
    })); } catch { /* Penyimpanan lokal mungkin tidak tersedia pada mode privat. */ }
  }, [settingsLoaded, wallpaper, wifiEnabled, bluetoothEnabled, soundVolume, screenLockEnabled, notificationsEnabled, displayScale, userName]);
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
      case 'berkas': return <div className="nd-files"><aside><b>Lokasi</b><span>⌂　Beranda</span><span>▣　Dokumen</span><span>▧　Unduhan</span><span>◈　Gambar</span><span>▤　Penyimpanan</span></aside><section><div className="nd-path">Beranda　›　Semua berkas</div><div className="nd-filegrid">{[['Dokumen','folder'],['Gambar','folder'],['Musik','folder'],['Video','folder'],['Proyek NUSANTARA','folder'],['Selamat datang.txt','file'],['Catatan.nusantara','file']].map(([name,type])=><div className="nd-file" key={name}><span>{type === 'folder' ? <Folder /> : <FileText />}</span><small>{name}</small></div>)}</div></section></div>;
      case 'peramban': return <div className="nd-browser"><div className="nd-address">⌕　https://nusantara.id　 <span>↻</span></div><div className="nd-browser-home"><div className="nd-mark">N</div><h2>Jelajahi dunia bersama NUSANTARA</h2><p>Peramban bawaan untuk aktivitas digitalmu.</p><input placeholder="Cari di internet atau masukkan alamat" /><div className="nd-shortcuts"><span>◎　Pencarian</span><span>◈　Berita</span><span>▦　Pustaka</span></div></div></div>;
      case 'editor': return <div className="nd-editor"><div className="nd-editor-side">PROYEK<br/><br/>▾ proyek-saya<br/>　▤ utama.nusantara<br/>　▤ catatan.nusantara</div><div className="nd-code"><div className="nd-tab">● utama.nusantara</div><pre>{'program HaloNusantara\n\nmulai\n    tampilkan("Halo, Nusantara!")\nselesai'}</pre><div className="nd-editor-foot">Siap　·　Bahasa NUSANTARA</div></div></div>;
      case 'terminal': return <div className="nd-terminal"><pre>{terminalText}</pre><form onSubmit={e => { e.preventDefault(); const form = e.currentTarget; const input = new FormData(form).get('cmd')?.toString() || ''; setTerminalText(t => t + '\n$ ' + input + '\n' + (input === 'bantuan' ? 'Perintah: bantuan, versi, bersihkan' : input === 'versi' ? 'NUSANTARA OS • Pratinjau desktop' : input === 'bersihkan' ? '' : 'Perintah simulasi diterima.')); form.reset(); }}><span>$</span><input name="cmd" aria-label="Perintah terminal" placeholder="Masukkan perintah..." autoComplete="off" /></form></div>;
      case 'pengaturan': return <div className="nd-settings">
        <aside className="nd-settings-nav">
          <b>Pengaturan</b>
          <button className={settingsSection==='tampilan'?'selected':''} onClick={()=>setSettingsSection('tampilan')}><Monitor/> Tampilan</button>
          <button className={settingsSection==='jaringan'?'selected':''} onClick={()=>setSettingsSection('jaringan')}><Wifi/> Jaringan</button>
          <button className={settingsSection==='suara'?'selected':''} onClick={()=>setSettingsSection('suara')}><Volume2/> Suara</button>
          <button className={settingsSection==='keamanan'?'selected':''} onClick={()=>setSettingsSection('keamanan')}><ShieldCheck/> Keamanan</button>
          <button className={settingsSection==='akun'?'selected':''} onClick={()=>setSettingsSection('akun')}><UserRound/> Akun</button>
        </aside>
        <section className="nd-settings-page">
          <div className={'nd-native-status'+(nativeSettingsAvailable?' available':'')} role="status"><b>{nativeSettingsAvailable?'Layanan sistem tersedia':'Layanan sistem native belum tersedia'}</b><span>{nativeSettingsAvailable?'Sebagian fitur memiliki penghubung sistem.':'Kontrol di bawah menyimpan preferensi antarmuka saja; perangkat keras belum dikendalikan.'}</span></div>
          {settingsSection==='tampilan'&&<><h2>Tampilan</h2><p>Atur wallpaper dan preferensi skala antarmuka.</p><h3>Wallpaper</h3><div className="nd-wallpapers">{(['malam','senja','laut'] as const).map(w=><button key={w} className={'nd-wallpaper nd-wall-'+w+(wallpaper===w?' selected':'')} onClick={()=>setWallpaper(w)}>{w==='malam'?'Malam Nusantara':w==='senja'?'Senja':'Laut tropis'}</button>)}</div><label className="nd-setting-row"><span><b>Skala tampilan</b><small>Ukuran elemen antarmuka desktop</small></span><select value={displayScale} onChange={e=>setDisplayScale(e.target.value)}><option>90%</option><option>100%</option><option>110%</option><option>125%</option></select></label></>}
          {settingsSection==='jaringan'&&<><h2>Jaringan</h2><p>Preferensi tampilan konektivitas. Status radio perangkat akan muncul setelah layanan native tersedia.</p><div className="nd-setting-row"><span><b>Preferensi Wi-Fi</b><small>{wifiEnabled?'Tanda pilihan Wi-Fi aktif':'Tanda pilihan Wi-Fi mati'}{nativeCapabilities.wifi?' · layanan tersedia':' · perangkat belum terhubung'}</small></span><button className={'nd-switch'+(wifiEnabled?' on':'')} role="switch" aria-checked={wifiEnabled} onClick={()=>setWifiEnabled(v=>!v)}>{wifiEnabled?'Aktif':'Mati'}</button></div><div className="nd-setting-row"><span><b>Preferensi Bluetooth</b><small>{nativeCapabilities.bluetooth?'Layanan tersedia':'Belum terhubung ke radio perangkat'}</small></span><button className={'nd-switch'+(bluetoothEnabled?' on':'')} role="switch" aria-checked={bluetoothEnabled} onClick={()=>setBluetoothEnabled(v=>!v)}>{bluetoothEnabled?'Aktif':'Mati'}</button></div><p className="nd-notice">Kontrol ini menyimpan preferensi desktop. Pemindaian jaringan dan radio perangkat memerlukan layanan sistem native yang belum terhubung.</p></>}
          {settingsSection==='suara'&&<><h2>Suara</h2><p>Atur preferensi tingkat volume antarmuka desktop.</p><label className="nd-volume"><span>Preferensi volume <b>{soundVolume}%</b></span><input type="range" min="0" max="100" value={soundVolume} onChange={e=>setSoundVolume(Number(e.target.value))}/></label><p className="nd-notice">Penggeser volume menyimpan preferensi. Pengaturan perangkat audio fisik memerlukan layanan audio native.</p></>}
          {settingsSection==='keamanan'&&<><h2>Keamanan dan privasi</h2><p>Kelola perlindungan dasar sesi desktop.</p><div className="nd-setting-row"><span><b>Preferensi kunci layar</b><small>Pengingat antarmuka; belum mengunci sesi sistem</small></span><button className={'nd-switch'+(screenLockEnabled?' on':'')} role="switch" aria-checked={screenLockEnabled} onClick={()=>setScreenLockEnabled(v=>!v)}>{screenLockEnabled?'Aktif':'Mati'}</button></div><div className="nd-setting-row"><span><b>Preferensi notifikasi</b><small>Pengaturan tampilan notifikasi pratinjau</small></span><button className={'nd-switch'+(notificationsEnabled?' on':'')} role="switch" aria-checked={notificationsEnabled} onClick={()=>setNotificationsEnabled(v=>!v)}>{notificationsEnabled?'Aktif':'Mati'}</button></div><p className="nd-notice">Kebijakan keamanan sistem, autentikasi, dan izin aplikasi belum terhubung ke kernel.</p></>}
          {settingsSection==='akun'&&<><h2>Akun pengguna</h2><p>Identitas yang ditampilkan pada menu utama desktop.</p><label className="nd-account-field">Nama pengguna<input maxLength={40} value={userName} onChange={e=>setUserName(e.target.value)} placeholder="Nama pengguna"/></label><div className="nd-account-preview"><span className="nd-user-avatar">N</span><div><b>{userName||'Pengguna NUSANTARA'}</b><small>Akun lokal pratinjau</small></div></div><p className="nd-notice">Penggantian nama ini hanya mengubah profil pada antarmuka pratinjau, bukan akun sistem native.</p></>}
        </section>
      </div>;
      case 'tentang': return <div className="nd-about"><div className="nd-about-logo">N</div><h2>NUSANTARA OS</h2><p>Sistem operasi mandiri yang dibangun untuk semua.</p><div className="nd-about-grid"><span>Versi<strong>Pratinjau pengembangan</strong></span><span>Bahasa<strong>Indonesia</strong></span><span>Arsitektur<strong>PC • ARM64</strong></span><span>Lisensi<strong>Apache-2.0</strong></span></div><small>Antarmuka desktop tahap awal — bukan bukti kernel telah menjalankan desktop native.</small></div>;
      case 'kalkulator': return <div className="nd-simple"><Calculator size={42}/><h2>Kalkulator</h2><p>Aplikasi kalkulator akan dihubungkan ke layanan sistem.</p></div>;
      case 'foto': return <div className="nd-simple"><ImageIcon size={42}/><h2>Galeri</h2><p>Belum ada gambar. Berkas gambar akan tampil di sini.</p></div>;
    }
  };

  return <main className={'nusantara-desktop wallpaper-'+wallpaper} onPointerMove={onPointerMove} onPointerUp={()=>{drag.current=null;}}>
    <div className="nd-topbar"><div className="nd-brand"><span className="nd-brand-mark">N</span><b>NUSANTARA</b></div><div className="nd-top-center">Ruang kerja</div><button className="nd-top-action" onClick={()=>setQuickOpen(v=>!v)}><Wifi size={15}/><Volume2 size={15}/><BatteryFull size={17}/><span>{clock.toLocaleTimeString('id-ID',{hour:'2-digit',minute:'2-digit'})}</span></button></div>
    <div className="nd-desktop-icons">{apps.slice(0,5).map(app=><button className="nd-desktop-icon" key={app.id} onDoubleClick={()=>openApp(app.id)} onClick={()=>setActive(app.id)}><span className={'nd-app-icon '+app.color}>{app.icon}</span><small>{app.title}</small></button>)}</div>
    {windows.filter(w=>!w.minimized).map(w=><section key={w.id} className={'nd-window'+(active===w.id?' focused':'')+(w.maximized?' maximized':'')} style={w.maximized?{}:{left:w.x,top:w.y,width:w.width,height:w.height}} onMouseDown={()=>setActive(w.id)}>
      <header className="nd-window-title" onPointerDown={e=>moveWindow(e,w.id)}><div className="nd-window-app">{apps.find(a=>a.id===w.id)?.icon}<b>{w.title}</b></div><div className="nd-window-controls"><button aria-label="Minimalkan" onClick={()=>setWindows(cur=>cur.map(x=>x.id===w.id?{...x,minimized:true}:x))}><Minus size={14}/></button><button aria-label="Maksimalkan" onClick={()=>setWindows(cur=>cur.map(x=>x.id===w.id?{...x,maximized:!x.maximized}:x))}><Square size={12}/></button><button aria-label="Tutup" onClick={()=>closeWindow(w.id)}><X size={15}/></button></div></header>
      <div className="nd-window-content">{renderContent(w.id)}</div>
    </section>)}
    {quickOpen&&<div className="nd-quick"><h3>Pengaturan cepat</h3><div className="nd-quick-grid"><button onClick={()=>setWifiEnabled(v=>!v)}><Wifi/> Wi-Fi {wifiEnabled?'Aktif':'Mati'}</button><button onClick={()=>{openApp('pengaturan');setSettingsSection('suara')}}><Volume2/> Suara</button><button><BatteryFull/> Daya</button><button onClick={()=>openApp('pengaturan')}><Settings/> Pengaturan</button></div><p>Perangkat siap digunakan</p></div>}
    {startOpen&&<section className="nd-start"><div className="nd-start-head"><div className="nd-user"><span className="nd-user-avatar">N</span><div><b>{userName||'Pengguna NUSANTARA'}</b><small>Akun lokal</small></div></div><button onClick={()=>setStartOpen(false)}><X size={16}/></button></div><label className="nd-search"><Search size={17}/><input value={search} onChange={e=>setSearch(e.target.value)} placeholder="Cari aplikasi, berkas, dan pengaturan"/></label><div className="nd-start-label">Aplikasi tersemat <button onClick={()=>setSearch('')}>Semua aplikasi <ChevronRight size={14}/></button></div><div className="nd-app-grid">{apps.filter(a=>a.title.toLowerCase().includes(search.toLowerCase())).map(app=><button key={app.id} onClick={()=>openApp(app.id)}><span className={'nd-app-icon '+app.color}>{app.icon}</span><small>{app.title}</small></button>)}</div><div className="nd-start-bottom"><span>◉　NUSANTARA OS</span><button aria-label="Daya"><Power size={17}/></button></div></section>}
    <nav className="nd-dock"><button className={'nd-dock-launcher'+(startOpen?' selected':'')} onClick={()=>setStartOpen(v=>!v)} aria-label="Menu utama"><Grid2X2 size={21}/></button><div className="nd-dock-divider"/>{apps.slice(0,7).map(app=><button key={app.id} className={'nd-dock-app'+(windows.some(w=>w.id===app.id&&!w.minimized)?' running':'')} onClick={()=>openApp(app.id)} title={app.title}><span className={'nd-app-icon '+app.color}>{app.icon}</span></button>)}<div className="nd-dock-spacer"/><button className="nd-dock-notify" onClick={()=>setQuickOpen(v=>!v)} aria-label="Notifikasi"><Bell size={18}/></button></nav>
    <div className="nd-desktop-hint">Klik dua kali ikon untuk membuka aplikasi</div>
  </main>;
}
