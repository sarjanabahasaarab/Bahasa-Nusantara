import React, { useCallback, useEffect, useState } from 'react';
import { KeyRound, RefreshCw, ShieldCheck, AlertTriangle, RotateCw } from 'lucide-react';
import { aktifkanKunciArsipAuditNAS, buatKunciArsipAuditNAS, statusSiklusKunciAuditNAS, periksaKompatibilitasArsipAuditNAS, type StatusSiklusKunciAuditNAS, type HasilKompatibilitasArsipAuditNAS } from './settings/layanan-riwayat-audit-nas';

export default function PengelolaKunciAuditNAS() {
  const [status, setStatus] = useState<StatusSiklusKunciAuditNAS>({
    tersedia: false, status: 'memeriksa', pesan: 'Status penyimpanan kunci sedang diperiksa.',
  });
  const [idLama, setIdLama] = useState('');
  const [kompatibilitas, setKompatibilitas] = useState<HasilKompatibilitasArsipAuditNAS | null>(null);
  const [sibuk, setSibuk] = useState(false);
  const [pesan, setPesan] = useState('Pengelolaan kunci hanya tersedia jika executable host menyediakan binding native dan otorisasi administrator.');

  const muat = useCallback(async () => {
    setSibuk(true);
    const hasil = await statusSiklusKunciAuditNAS();
    setStatus(hasil);
    setPesan(hasil.pesan);
    setSibuk(false);
  }, []);

  const buat = useCallback(async () => {
    if (!window.confirm('Buat kunci AES-256 baru dan jadikan aktif? Kunci lama tetap disimpan agar arsip sebelumnya masih dapat dibuka.')) return;
    setSibuk(true);
    const hasil = await buatKunciArsipAuditNAS();
    setPesan(hasil.pesan);
    await muat();
    setSibuk(false);
  }, [muat]);

  const periksaArsip = useCallback(async () => {
    setSibuk(true);
    const hasil = await periksaKompatibilitasArsipAuditNAS();
    setKompatibilitas(hasil);
    setPesan(hasil.pesan);
    setSibuk(false);
  }, []);

  const aktifkan = useCallback(async () => {
    if (!window.confirm('Aktifkan kembali ID kunci ini? Arsip lama yang menggunakan kunci tersebut dapat dibaca kembali.')) return;
    setSibuk(true);
    const hasil = await aktifkanKunciArsipAuditNAS(idLama.trim());
    setPesan(hasil.pesan);
    await muat();
    setSibuk(false);
  }, [idLama, muat]);

  useEffect(() => { void muat(); }, [muat]);

  return <section className="nsp-audit-key" aria-label="Pengelolaan kunci enkripsi arsip audit">
    <header className="nsp-audit-toolbar">
      <div><h3><KeyRound size={17}/> Kunci enkripsi arsip audit</h3><p>Kunci AES-256 disimpan di Secret Service, Credential Manager, atau Keychain. Material kunci tidak pernah dikirim ke renderer.</p></div>
      <button type="button" onClick={() => void muat()} disabled={sibuk}><RefreshCw size={14}/> Periksa</button>
    </header>
    <div className={'nsp-audit-status' + (status.tersedia ? ' ready' : '')} role="status">
      {status.tersedia ? <ShieldCheck size={16}/> : <AlertTriangle size={16}/>}
      <span>{pesan}</span>
    </div>
    {status.tersedia && <p className="nsp-audit-note">ID kunci aktif: <code>{status.idAktif}</code></p>}
    <div className="nsp-audit-key-actions">
      <button type="button" onClick={() => void periksaArsip()} disabled={sibuk}><ShieldCheck size={14}/> Periksa kompatibilitas semua arsip</button>
      <button type="button" onClick={() => void buat()} disabled={sibuk}><RotateCw size={14}/> Buat &amp; aktifkan kunci baru</button>
      <label>Aktifkan kembali kunci tersimpan
        <input value={idLama} onChange={e => setIdLama(e.target.value)} maxLength={80} placeholder="Masukkan ID kunci arsip"/>
      </label>
      <button type="button" onClick={() => void aktifkan()} disabled={sibuk || !/^[a-zA-Z0-9._-]{1,80}$/.test(idLama.trim())}>Aktifkan ID kunci</button>
    </div>
    {kompatibilitas && kompatibilitas.tersedia && <div className={'nsp-audit-compat' + (kompatibilitas.kompatibel ? ' ready' : ' warning')} role="status">
      <strong>{kompatibilitas.kompatibel ? 'Semua arsip kompatibel' : 'Ada arsip yang perlu dipulihkan'}</strong>
      <p>{kompatibilitas.jumlahTerverifikasi} dari {kompatibilitas.jumlahArsip} arsip berhasil dibuka dan diverifikasi; {kompatibilitas.jumlahGagal} gagal.</p>
      {kompatibilitas.gagal.length > 0 && <ul>{kompatibilitas.gagal.map(item => <li key={item.nama}><code>{item.nama}</code> — {item.alasan}</li>)}</ul>}
    </div>}
    <p className="nsp-audit-note">Kunci lama tidak dihapus. Jangan mengaktifkan kunci lain sebelum memastikan arsip yang sudah ada tetap dapat didekripsi. Jika binding native atau izin administrator tidak tersedia, semua tindakan akan ditolak oleh host.</p>
  </section>;
}
