import React, { useCallback, useEffect, useState } from 'react';
import { KeyRound, RefreshCw, ShieldCheck, AlertTriangle, RotateCw } from 'lucide-react';
import { aktifkanKunciArsipAuditNAS, buatKunciArsipAuditNAS, statusSiklusKunciAuditNAS, periksaKompatibilitasArsipAuditNAS, cadangkanKunciAuditNAS, pulihkanCadanganKunciAuditNAS, statusCadanganKunciAuditNAS, type StatusCadanganKunciAuditNAS, type StatusSiklusKunciAuditNAS, type HasilKompatibilitasArsipAuditNAS } from './settings/layanan-riwayat-audit-nas';

export default function PengelolaKunciAuditNAS() {
  const [status, setStatus] = useState<StatusSiklusKunciAuditNAS>({
    tersedia: false, status: 'memeriksa', pesan: 'Status penyimpanan kunci sedang diperiksa.',
  });
  const [idLama, setIdLama] = useState('');
  const [kompatibilitas, setKompatibilitas] = useState<HasilKompatibilitasArsipAuditNAS | null>(null);
  const [sibuk, setSibuk] = useState(false);
  const [pesan, setPesan] = useState('Pengelolaan kunci hanya tersedia jika executable host menyediakan binding native dan otorisasi administrator.');
  const [kataSandiCadangan, setKataSandiCadangan] = useState('');
  const [statusCadangan, setStatusCadangan] = useState<StatusCadanganKunciAuditNAS>({ tersedia: false, terakhirDisimpanPada: null, idKunci: null, ukuranByte: null, integritas: 'tidak_dapat_diperiksa', pesan: 'Status cadangan sedang diperiksa.' });
  const [kataSandiPemulihan, setKataSandiPemulihan] = useState('');

  const muat = useCallback(async () => {
    setSibuk(true);
    const hasil = await statusSiklusKunciAuditNAS();
    setStatus(hasil);
    setPesan(hasil.pesan);
    setSibuk(false);
  }, []);

  const muatCadangan = useCallback(async () => {
    const hasil = await statusCadanganKunciAuditNAS();
    setStatusCadangan(hasil);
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

  const cadangkan = useCallback(async () => {
    if (!status.idAktif || !window.confirm('Simpan cadangan terenkripsi kunci aktif melalui dialog berkas sistem? Simpan kata sandinya di tempat aman terpisah.')) return;
    setSibuk(true);
    const hasil = await cadangkanKunciAuditNAS(status.idAktif, kataSandiCadangan);
    setPesan(hasil.pesan);
    setKataSandiCadangan('');
    await muatCadangan();
    setSibuk(false);
  }, [status.idAktif, kataSandiCadangan, muatCadangan]);

  const pulihkanCadangan = useCallback(async () => {
    if (!window.confirm('Pilih berkas cadangan melalui dialog sistem dan pulihkan sebagai kunci nonaktif? Kunci aktif tidak akan berubah.')) return;
    setSibuk(true);
    const hasil = await pulihkanCadanganKunciAuditNAS(kataSandiPemulihan);
    setPesan(hasil.pesan);
    setKataSandiPemulihan('');
    if (hasil.berhasil && hasil.id) setIdLama(hasil.id);
    setSibuk(false);
  }, [kataSandiPemulihan]);

  const aktifkan = useCallback(async () => {
    if (!window.confirm('Aktifkan kembali ID kunci ini? Arsip lama yang menggunakan kunci tersebut dapat dibaca kembali.')) return;
    setSibuk(true);
    const hasil = await aktifkanKunciArsipAuditNAS(idLama.trim());
    setPesan(hasil.pesan);
    await muat();
    setSibuk(false);
  }, [idLama, muat]);

  useEffect(() => { void muat(); void muatCadangan(); }, [muat, muatCadangan]);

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
    <section className="nsp-audit-key-backup" aria-label="Cadangan dan pemulihan kunci">
      <h4>Cadangan &amp; pemulihan kunci</h4>
      <div className={'nsp-audit-status' + (statusCadangan.tersedia && statusCadangan.integritas === 'terverifikasi' ? ' ready' : '')} role="status">
        <span>{statusCadangan.pesan}</span>
      </div>
      {statusCadangan.tersedia && <p className="nsp-audit-note">
        Cadangan terakhir: <strong>{new Date(statusCadangan.terakhirDisimpanPada as string).toLocaleString('id-ID')}</strong>
        {' · '}ID kunci: <code>{statusCadangan.idKunci}</code>
        {' · '}{statusCadangan.ukuranByte?.toLocaleString('id-ID')} byte{' · '}Integritas: <strong>{statusCadangan.integritas === 'terverifikasi' ? 'Terverifikasi' : statusCadangan.integritas === 'hilang' ? 'Berkas hilang' : statusCadangan.integritas === 'berubah' ? 'Berkas berubah' : 'Belum dapat diperiksa'}</strong>
      </p>}

      <label>Kata sandi cadangan (minimal 12 karakter)
        <input type="password" autoComplete="new-password" value={kataSandiCadangan} onChange={e => setKataSandiCadangan(e.target.value)} maxLength={1024} />
      </label>
      <button type="button" onClick={() => void cadangkan()} disabled={sibuk || !status.tersedia || kataSandiCadangan.length < 12}>Simpan cadangan kunci aktif</button>
      <label>Kata sandi untuk membuka cadangan
        <input type="password" autoComplete="current-password" value={kataSandiPemulihan} onChange={e => setKataSandiPemulihan(e.target.value)} maxLength={1024} />
      </label>
      <button type="button" onClick={() => void pulihkanCadangan()} disabled={sibuk || kataSandiPemulihan.length < 12}>Pilih berkas &amp; pulihkan kunci</button>
      <p className="nsp-audit-note">Berkas dipilih/disimpan melalui dialog native host. Renderer tidak menerima jalur berkas. Kunci hasil pemulihan tetap nonaktif sampai administrator mengaktifkannya secara terpisah.</p>
    </section>
    <p className="nsp-audit-note">Kunci lama tidak dihapus. Jangan mengaktifkan kunci lain sebelum memastikan arsip yang sudah ada tetap dapat didekripsi. Jika binding native atau izin administrator tidak tersedia, semua tindakan akan ditolak oleh host.</p>
  </section>;
}
