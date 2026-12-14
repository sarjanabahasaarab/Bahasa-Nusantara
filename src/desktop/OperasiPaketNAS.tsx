import React, { useState } from 'react';
import { AlertTriangle, Download, Trash2, ShieldCheck, PackageCheck } from 'lucide-react';
import {
  hapusPaketNASDesktop, pasangPaketNASDesktop, pratinjauPaketNASDesktop,
  type PratinjauPaketNASDesktop,
} from './settings/layanan-operasi-nas';
import type { AplikasiTerpasangDesktop } from './settings/layanan-manajemen-aplikasi';
import { periksaDependensiPaketNASDesktop, dependensiMasihSama, type HasilPemeriksaanDependensiNAS } from './settings/layanan-dependensi-nas';

export default function OperasiPaketNAS({ aplikasi, onComplete }: {
  aplikasi: AplikasiTerpasangDesktop[];
  onComplete: () => void;
}) {
  const [pratinjau, setPratinjau] = useState<PratinjauPaketNASDesktop>();
  const [dependensi, setDependensi] = useState<HasilPemeriksaanDependensiNAS>();
  const [izin, setIzin] = useState<string[]>([]);
  const [pesan, setPesan] = useState('Pemasangan dan penghapusan hanya tersedia melalui host native yang tervalidasi.');
  const [memproses, setMemproses] = useState(false);
  const [idHapus, setIdHapus] = useState('');
  const [konfirmasi, setKonfirmasi] = useState('');

  async function periksaPaket() {
    setMemproses(true); setPratinjau(undefined); setDependensi(undefined); setIzin([]);
    const hasil = await pratinjauPaketNASDesktop();
    setPesan(hasil.pesan);
    if (hasil.pratinjau) {
      setPratinjau(hasil.pratinjau);
      setIzin([]);
      const pemeriksaan = await periksaDependensiPaketNASDesktop(hasil.pratinjau.idPratinjau);
      setDependensi(pemeriksaan);
      setPesan(pemeriksaan.pesan);
    }
    setMemproses(false);
  }

  async function pasang() {
    if (!pratinjau || !pratinjau.dapatDipasang || !dependensi?.dapatDipasang ||
        izin.length !== pratinjau.izin.length) return;
    if (!window.confirm('Pasang ' + pratinjau.nama + ' versi ' + pratinjau.versi + '? Pastikan seluruh izin telah kamu tinjau.')) return;
    setMemproses(true);
    const pemeriksaanTerbaru = await periksaDependensiPaketNASDesktop(pratinjau.idPratinjau);
    if (!dependensiMasihSama(dependensi, pemeriksaanTerbaru)) {
      setDependensi(pemeriksaanTerbaru);
      setPesan('Dependensi berubah sejak pratinjau. Pemasangan dibatalkan; periksa kembali paket dan dependensinya.');
      setMemproses(false);
      return;
    }
    const hasil = await pasangPaketNASDesktop(
      pratinjau.idPratinjau,
      izin,
      dependensi.daftar.map(item => ({
        id: item.id,
        versiDiminta: item.versiDiminta,
        versiTerpasang: item.versiTerpasang,
        status: 'terpenuhi' as const,
      })),
    );
    setPesan(hasil.pesan);
    if (hasil.berhasil) { setPratinjau(undefined); setDependensi(undefined); setIzin([]); onComplete(); }
    setMemproses(false);
  }

  async function hapus() {
    if (!idHapus || konfirmasi !== idHapus) return;
    const target = aplikasi.find(item => item.id === idHapus);
    if (!target || !window.confirm('Hapus aplikasi ' + target.nama + '? Tindakan ini menghapus direktori instalasi aplikasi.')) return;
    setMemproses(true);
    const hasil = await hapusPaketNASDesktop(idHapus, konfirmasi);
    setPesan(hasil.pesan);
    if (hasil.berhasil) { setIdHapus(''); setKonfirmasi(''); onComplete(); }
    setMemproses(false);
  }

  return <section className="nsp-nas-operations" aria-label="Pemasangan dan penghapusan paket NAS">
    <header><div><h3>Pasang aplikasi .NAS</h3><p>Pilih paket melalui pemilih berkas host. Jalur lokal tidak dikirim oleh antarmuka.</p></div><button type="button" onClick={() => void periksaPaket()} disabled={memproses}><Download size={15}/> {memproses ? 'Memproses…' : 'Pilih & periksa paket'}</button></header>
    {pratinjau && <article className="nsp-nas-preview">
      <div className="nsp-nas-preview-title"><PackageCheck size={19}/><div><b>{pratinjau.nama}</b><small>{pratinjau.idAplikasi} · versi {pratinjau.versi} · {(pratinjau.ukuranByte / 1048576).toLocaleString('id-ID',{maximumFractionDigits:1})} MiB</small></div></div>
      <p>Penerbit: {pratinjau.penerbit}</p>
      <div className="nsp-nas-checks">
        <span>{pratinjau.ditandatangani ? 'Tanda tangan valid' : 'Tidak ditandatangani'}</span>
        <span>{pratinjau.penerbitTepercaya ? 'Penerbit tepercaya' : 'Penerbit belum tepercaya'}</span>
        <span>{pratinjau.targetKompatibel ? 'Target kompatibel' : 'Target tidak kompatibel'}</span>
      </div>
      {pratinjau.izin.length > 0 && <div className="nsp-nas-permissions"><b>Tinjau dan setujui izin</b>
        {pratinjau.izin.map(item => <label key={item}><input type="checkbox" checked={izin.includes(item)} onChange={event => setIzin(old => event.target.checked ? [...old,item] : old.filter(x => x !== item))}/>{item}</label>)}
      </div>}
      {pratinjau.alasan.map((alasan,i) => <p className="nsp-nas-warning" key={i}><AlertTriangle size={14}/>{alasan}</p>)}
      <div className="nsp-nas-dependencies" aria-live="polite"><b>Pemeriksaan dependensi & konflik versi</b>
        {!dependensi ? <p>Dependensi belum diperiksa; pemasangan dikunci.</p> : <><p>{dependensi.pesan}</p>
          {dependensi.daftar.map(item => <p key={item.id}><span>{item.status === 'terpenuhi' ? '✓' : '⚠'}</span> {item.id} · diminta {item.versiDiminta} · terpasang {item.versiTerpasang ?? 'belum ada'} · {item.status}</p>)}
          {dependensi.siklus.length > 0 && <p className="nsp-nas-warning">Siklus dependensi: {dependensi.siklus.join(' → ')}</p>}
          {dependensi.konflik.map((item,i) => <p className="nsp-nas-warning" key={i}>Konflik: {item}</p>)}
        </>}
      </div>
      <button className="nsp-nas-primary" type="button" onClick={() => void pasang()} disabled={memproses || !pratinjau.dapatDipasang || !dependensi?.dapatDipasang || izin.length !== pratinjau.izin.length}>Setujui izin & pasang</button>
    </article>}
    <div className="nsp-nas-uninstall">
      <b>Hapus aplikasi terpasang</b>
      <select value={idHapus} onChange={event => {setIdHapus(event.target.value);setKonfirmasi('');}} aria-label="Pilih aplikasi untuk dihapus">
        <option value="">Pilih aplikasi…</option>
        {aplikasi.map(item => <option key={item.id} value={item.id}>{item.nama} ({item.id})</option>)}
      </select>
      {idHapus && <><label>Ketik ulang ID aplikasi untuk mengonfirmasi</label><input value={konfirmasi} onChange={event => setKonfirmasi(event.target.value)} placeholder={idHapus}/><button className="nsp-nas-danger" type="button" disabled={memproses || konfirmasi !== idHapus} onClick={() => void hapus()}><Trash2 size={14}/> Hapus aplikasi</button></>}
    </div>
    <div className="nsp-nas-operation-status" role="status"><ShieldCheck size={15}/><span>{pesan}</span></div>
    <p className="nsp-nas-safety">Paket yang tidak ditandatangani, penerbitnya tidak dipercaya, atau targetnya tidak cocok akan ditolak. Host bertanggung jawab atas staging, verifikasi integritas, jurnal transaksi, rollback, dan audit operasi.</p>
  </section>;
}
