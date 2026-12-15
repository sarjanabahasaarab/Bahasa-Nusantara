import React, { useEffect, useState } from 'react';
import { Cpu, HardDrive, Monitor, Package, RefreshCw, Server } from 'lucide-react';
import { normalisasiInformasiSistem, type InformasiSistem } from './settings/inventaris-sistem';

function nilai(teks?: string, angka?: number, satuan = ''): string {
  if (teks) return teks;
  return angka === undefined ? 'Belum dilaporkan host native' : angka.toLocaleString('id-ID') + satuan;
}
function ukuran(bytes?: number): string {
  if (bytes === undefined) return 'Belum dilaporkan host native';
  const gb = bytes / (1024 ** 3);
  return gb.toLocaleString('id-ID', { maximumFractionDigits: 1 }) + ' GB';
}
function Kartu({ judul, isi }: { judul: string; isi: string }) {
  return <div className="nsp-about-item"><small>{judul}</small><b>{isi}</b></div>;
}

export default function PengaturanTentangSistem() {
  const [data, setData] = useState<InformasiSistem>();
  const [status, setStatus] = useState<'memuat' | 'tersedia' | 'tidak-tersedia' | 'gagal'>('memuat');
  const [pembaruan, setPembaruan] = useState(0);
  useEffect(() => {
    let aktif = true;
    const host = typeof window !== 'undefined' ? window.nusantaraNative : undefined;
    const sumber = host?.informasiSistem;
    if (!sumber || typeof sumber.baca !== 'function') {
      setData(undefined); setStatus('tidak-tersedia');
      return () => { aktif = false; };
    }
    setStatus('memuat');
    sumber.baca().then(hasil => {
      if (!aktif) return;
      const aman = normalisasiInformasiSistem(hasil);
      setData(aman);
      setStatus(aman ? 'tersedia' : 'gagal');
    }).catch(() => { if (aktif) { setData(undefined); setStatus('gagal'); } });
    return () => { aktif = false; };
  }, [pembaruan]);

  const i = data?.identitas, p = data?.perangkat, l = data?.perangkatLunak;
  return <article className="nsp-about-system">
    <header className="nsp-about-hero">
      <span className="nsp-about-mark">N</span>
      <div><small>INFORMASI SISTEM</small><h3>NUSANTARA OS</h3><p>Satu tempat untuk identitas OS, spesifikasi perangkat, dan komponen perangkat lunak.</p></div>
    </header>
    <div className={'nsp-about-status '+(status === 'tersedia' ? 'ready' : '')} role="status">
      <span>{status === 'tersedia' ? 'Inventaris diterima dari host native.' : status === 'memuat' ? 'Sedang membaca inventaris sistem…' : status === 'gagal' ? 'Respons inventaris tidak valid atau gagal dibaca.' : 'Host native belum menyediakan inventaris sistem. Halaman ini tidak mengarang spesifikasi perangkat.'}</span>
      <button type="button" onClick={() => setPembaruan(v => v + 1)}><RefreshCw size={14}/> Perbarui</button>
    </div>
    <section><h4><Server size={16}/> Identitas dan edisi OS</h4><div className="nsp-about-grid">
      <Kartu judul="Nama sistem operasi" isi={nilai(i?.namaOs, undefined) === 'Belum dilaporkan host native' ? 'NUSANTARA OS' : nilai(i?.namaOs)}/>
      <Kartu judul="Jenis sistem operasi" isi="Sistem operasi mandiri NUSANTARA"/>
      <Kartu judul="Edisi" isi={nilai(i?.edisi)}/><Kartu judul="Versi dan build" isi={[i?.versi, i?.build].filter(Boolean).join(' · ') || 'Belum dilaporkan host native'}/>
      <Kartu judul="Arsitektur" isi={nilai(i?.arsitektur)}/><Kartu judul="Kernel" isi={nilai(i?.kernel)}/>
      <Kartu judul="Lingkungan desktop" isi={nilai(i?.desktop)}/><Kartu judul="Bahasa utama" isi={nilai(i?.bahasa, undefined) === 'Belum dilaporkan host native' ? 'Bahasa Indonesia (target utama)' : nilai(i?.bahasa)}/>
      <Kartu judul="Lisensi" isi={nilai(i?.lisensi, undefined) === 'Belum dilaporkan host native' ? 'Apache-2.0 (komponen proyek)' : nilai(i?.lisensi)}/>
    </div></section>
    <section><h4><Cpu size={16}/> Spesifikasi perangkat keras</h4><div className="nsp-about-grid">
      <Kartu judul="Prosesor" isi={nilai(p?.prosesor)}/><Kartu judul="Inti logis CPU" isi={nilai(undefined,p?.intiLogis,' inti')}/>
      <Kartu judul="RAM terpasang" isi={p?.ramTotalMb === undefined ? nilai() : (p.ramTotalMb / 1024).toLocaleString('id-ID',{maximumFractionDigits:1})+' GB'}/>
      <Kartu judul="GPU / grafis" isi={nilai(p?.gpu)}/><Kartu judul="Penyimpanan total" isi={ukuran(p?.penyimpananTotalBytes)}/>
      <Kartu judul="Firmware" isi={nilai(p?.firmware)}/><Kartu judul="Layar" isi={nilai(p?.layar)}/>
      <Kartu judul="Audio" isi={nilai(p?.perangkatAudio)}/><Kartu judul="Jaringan" isi={nilai(p?.jaringan)}/>
    </div></section>
    <section><h4><Package size={16}/> Perangkat lunak dan komponen</h4><div className="nsp-about-grid">
      <Kartu judul="Versi kernel" isi={nilai(l?.kernelVersi)}/><Kartu judul="Versi desktop" isi={nilai(l?.desktopVersi)}/>
      <Kartu judul="Sistem berkas" isi={nilai(l?.sistemBerkas)}/><Kartu judul="Jumlah driver" isi={nilai(undefined,l?.driverTerpasang,' driver')}/>
    </div><div className="nsp-about-runtime"><b>Runtime terdeteksi</b>{l?.runtime?.length ? l.runtime.map(x => <span key={x}>{x}</span>) : <small>Belum dilaporkan host native</small>}</div></section>
    <p className="nsp-about-foot"><HardDrive size={14}/> Data perangkat hanya dianggap resmi jika dilaporkan oleh host native NUSANTARA yang tervalidasi. Kolom yang belum tersedia akan tetap ditandai secara jujur.</p>
  </article>;
}
