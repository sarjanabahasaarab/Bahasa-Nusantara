import React, { useMemo, useState } from 'react';
import { Code2, Copy, Download, Eye, Image as ImageIcon, Layers, MonitorPlay, Plus, Smartphone, Trash2 } from 'lucide-react';
import { buatIdKomponen, buatKodeNusantara, KOMPONEN_AWAL, KomponenVisual, JenisKomponenVisual, ProyekVisual, validasiProyekVisual } from '../visual-builder/model';

const labelJenis: Record<JenisKomponenVisual, string> = {
  teks: 'Teks', tombol: 'Tombol', masukan: 'Kolom masukan', gambar: 'Gambar', kartu: 'Kartu',
};

export default function StudioPerancangVisual() {
  const [nama, setNama] = useState('AplikasiSaya');
  const [komponen, setKomponen] = useState<KomponenVisual[]>(KOMPONEN_AWAL);
  const [terpilih, setTerpilih] = useState(KOMPONEN_AWAL[0].id);
  const [tab, setTab] = useState<'kanvas' | 'kode'>('kanvas');
  const [lebarPratinjau, setLebarPratinjau] = useState<'ponsel' | 'desktop'>('ponsel');
  const [pesan, setPesan] = useState('');
  const [memuatPratinjau, setMemuatPratinjau] = useState(false);
  const aktif = komponen.find(item => item.id === terpilih);
  const kode = useMemo(() => buatKodeNusantara({ versi: 1, nama, komponen }), [nama, komponen]);

  const tambah = (jenis: JenisKomponenVisual) => {
    const id = buatIdKomponen(jenis, komponen.filter(item => item.jenis === jenis).length + 1);
    const item: KomponenVisual = {
      id, jenis, judul: labelJenis[jenis],
      isi: jenis === 'teks' ? 'Teks baru' : jenis === 'tombol' ? 'Klik di sini' : jenis === 'masukan' ? 'Masukkan nilai...' : jenis === 'gambar' ? 'https://contoh.id/gambar.png' : 'Deskripsi kartu baru',
      lebar: 'penuh',
    };
    setKomponen(sebelumnya => [...sebelumnya, item]);
    setTerpilih(id);
  };

  const ubahAktif = (perubahan: Partial<KomponenVisual>) => {
    setKomponen(sebelumnya => sebelumnya.map(item => item.id === terpilih ? { ...item, ...perubahan } : item));
  };

  const unduh = (namaBerkas: string, isi: string, tipe: string) => {
    const url = URL.createObjectURL(new Blob([isi], { type: tipe }));
    const tautan = document.createElement('a');
    tautan.href = url;
    tautan.download = namaBerkas;
    tautan.click();
    URL.revokeObjectURL(url);
  };

  const bukaPratinjauNative = async () => {
    const tabPratinjau = window.open('about:blank', '_blank');
    if (!tabPratinjau) {
      setPesan('Browser memblokir tab baru. Izinkan pop-up untuk membuka pratinjau.');
      return;
    }
    setMemuatPratinjau(true);
    setPesan('Menyiapkan host GUI NUSANTARA...');
    try {
      const respons = await fetch('/__nusantara/visual-preview', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ versi: 1, nama, komponen }),
      });
      const hasil = await respons.json() as { berhasil?: boolean; url?: string; pesan?: string };
      if (!respons.ok || !hasil.berhasil || typeof hasil.url !== 'string') {
        throw new Error(hasil.pesan || 'Host pratinjau tidak dapat dijalankan.');
      }
      tabPratinjau.location.href = hasil.url;
      setPesan('Pratinjau GUI berhasil dibuka pada tab baru.');
    } catch (galat) {
      tabPratinjau.close();
      const detail = galat instanceof Error ? galat.message : 'layanan pratinjau tidak merespons';
      setPesan('Pratinjau tidak tersedia: ' + detail + '. Jalankan studio melalui npm run dev pada komputer lokal.');
    } finally {
      setMemuatPratinjau(false);
    }
  };

  const salinKode = async () => {
    try {
      await navigator.clipboard.writeText(kode);
      setPesan('Kode berhasil disalin.');
    } catch {
      setPesan('Clipboard tidak tersedia. Gunakan tombol Unduh Kode.');
    }
  };

  const imporProyek = async (berkas?: File) => {
    if (!berkas) return;
    try {
      const nilai: unknown = JSON.parse(await berkas.text());
      if (!validasiProyekVisual(nilai)) throw new Error('Struktur proyek tidak sesuai versi 1.');
      setNama(nilai.nama);
      setKomponen(nilai.komponen);
      setTerpilih(nilai.komponen[0]?.id ?? '');
      setPesan('Proyek berhasil dimuat.');
    } catch (galat) {
      setPesan(galat instanceof Error ? galat.message : 'Berkas proyek tidak valid.');
    }
  };

  return (
    <div className="space-y-5 text-slate-100">
      <section className="rounded-2xl border border-slate-800 bg-slate-900 p-5">
        <div className="flex flex-wrap items-start justify-between gap-4">
          <div>
            <div className="mb-2 flex items-center gap-2 text-emerald-300"><Layers className="h-5 w-5" /><span className="text-xs font-bold uppercase tracking-wider">Studio Perancang Visual · Tahap awal</span></div>
            <h2 className="text-2xl font-bold">Buat aplikasi tanpa mulai dari kode kosong</h2>
            <p className="mt-1 max-w-3xl text-sm text-slate-400">Susun komponen, atur propertinya, lihat pratinjau, lalu hasilkan kode aplikasi NUSANTARA yang memakai GUI Framework resmi.</p>
          </div>
          <div className="flex flex-wrap gap-2">
            <button onClick={() => unduh(`${nama || 'proyek'}.nusantara.json`, JSON.stringify({ versi: 1, nama, komponen }, null, 2), 'application/json')} className="rounded-lg border border-slate-700 bg-slate-800 px-3 py-2 text-xs hover:bg-slate-700"><Download className="mr-1 inline h-4 w-4" />Simpan Proyek</button>
            <label className="cursor-pointer rounded-lg border border-slate-700 bg-slate-800 px-3 py-2 text-xs hover:bg-slate-700">Muat Proyek<input type="file" accept=".json,application/json" className="hidden" onChange={e => imporProyek(e.target.files?.[0])} /></label>
          </div>
        </div>
        <div className="mt-4 grid gap-3 md:grid-cols-[1fr_auto]">
          <label className="text-xs text-slate-400">Nama aplikasi<input value={nama} onChange={e => setNama(e.target.value)} className="mt-1 block w-full rounded-lg border border-slate-700 bg-slate-950 px-3 py-2 text-sm text-white" /></label>
          <div className="flex items-end gap-2">
            <button onClick={() => setTab('kanvas')} className={`rounded-lg px-3 py-2 text-xs ${tab === 'kanvas' ? 'bg-emerald-600 text-white' : 'bg-slate-800 text-slate-300'}`}><Eye className="mr-1 inline h-4 w-4" />Kanvas</button>
            <button onClick={() => setTab('kode')} className={`rounded-lg px-3 py-2 text-xs ${tab === 'kode' ? 'bg-emerald-600 text-white' : 'bg-slate-800 text-slate-300'}`}><Code2 className="mr-1 inline h-4 w-4" />Kode</button><button onClick={bukaPratinjauNative} disabled={memuatPratinjau} className="rounded-lg bg-sky-700 px-3 py-2 text-xs text-white hover:bg-sky-600 disabled:cursor-wait disabled:opacity-60"><MonitorPlay className="mr-1 inline h-4 w-4" />{memuatPratinjau ? "Menyiapkan..." : "Buka Pratinjau Native"}</button>
          </div>
        </div>
      </section>

      {tab === 'kanvas' ? <div className="grid gap-4 xl:grid-cols-[220px_minmax(0,1fr)_260px]">
        <aside className="rounded-2xl border border-slate-800 bg-slate-900 p-4">
          <h3 className="mb-3 text-sm font-bold">Komponen</h3>
          <div className="space-y-2">
            {(['teks', 'tombol', 'masukan', 'gambar', 'kartu'] as JenisKomponenVisual[]).map(jenis => <button key={jenis} onClick={() => tambah(jenis)} className="flex w-full items-center justify-between rounded-lg border border-slate-800 bg-slate-950 px-3 py-2 text-left text-xs hover:border-emerald-600"><span>{labelJenis[jenis]}</span><Plus className="h-4 w-4 text-emerald-400" /></button>)}
          </div>
          <h3 className="mb-2 mt-5 text-sm font-bold">Susunan layar</h3>
          <div className="space-y-1">{komponen.map(item => <button key={item.id} onClick={() => setTerpilih(item.id)} className={`w-full truncate rounded-lg px-2 py-2 text-left text-xs ${terpilih === item.id ? 'bg-emerald-950 text-emerald-200 ring-1 ring-emerald-700' : 'bg-slate-950 text-slate-400 hover:text-white'}`}>{labelJenis[item.jenis]} · {item.judul}</button>)}</div>
        </aside>

        <section className="rounded-2xl border border-slate-800 bg-slate-900 p-4">
          <div className="mb-3 flex flex-wrap items-center justify-between gap-2"><h3 className="text-sm font-bold">Pratinjau aplikasi</h3><div className="flex gap-1"><button onClick={() => setLebarPratinjau('ponsel')} className={`rounded px-2 py-1 text-xs ${lebarPratinjau === 'ponsel' ? 'bg-sky-900 text-sky-200' : 'bg-slate-800 text-slate-400'}`}><Smartphone className="mr-1 inline h-3.5 w-3.5" />Ponsel</button><button onClick={() => setLebarPratinjau('desktop')} className={`rounded px-2 py-1 text-xs ${lebarPratinjau === 'desktop' ? 'bg-sky-900 text-sky-200' : 'bg-slate-800 text-slate-400'}`}>Desktop</button></div></div>
          <div className={`mx-auto min-h-[420px] rounded-2xl border border-slate-700 bg-slate-950 p-4 shadow-inner ${lebarPratinjau === 'ponsel' ? 'max-w-sm' : 'max-w-full'}`}>
            <div className="mb-5 flex items-center justify-between border-b border-slate-800 pb-3"><span className="text-sm font-bold">{nama || 'Aplikasi Baru'}</span><span className="text-[10px] text-slate-500">Pratinjau · bukan aplikasi native</span></div>
            <div className="space-y-3">{komponen.map(item => <div key={item.id} onClick={() => setTerpilih(item.id)} className={`cursor-pointer rounded-xl border p-3 transition ${item.lebar === 'penuh' ? 'w-full' : 'w-fit max-w-full'} ${terpilih === item.id ? 'border-emerald-500 bg-emerald-950/30' : 'border-slate-800 bg-slate-900 hover:border-slate-600'}`}>
              {item.jenis === 'teks' && <div className="text-base font-semibold">{item.isi}</div>}
              {item.jenis === 'tombol' && <button type="button" className="rounded-lg bg-emerald-600 px-4 py-2 text-sm font-semibold">{item.isi}</button>}
              {item.jenis === 'masukan' && <input disabled placeholder={item.isi} className="w-full rounded-lg border border-slate-700 bg-slate-950 px-3 py-2 text-sm" />}
              {item.jenis === 'gambar' && <div className="flex items-center gap-2 text-xs text-slate-400"><ImageIcon className="h-5 w-5" />Sumber gambar: {item.isi}</div>}
              {item.jenis === 'kartu' && <div><div className="mb-1 text-xs font-bold text-emerald-300">{item.judul}</div><p className="text-sm text-slate-300">{item.isi}</p></div>}
            </div>)}</div>
            {komponen.length === 0 && <p className="py-16 text-center text-sm text-slate-500">Tambahkan komponen dari panel kiri.</p>}
          </div>
        </section>

        <aside className="rounded-2xl border border-slate-800 bg-slate-900 p-4">
          <h3 className="mb-3 text-sm font-bold">Properti komponen</h3>
          {aktif ? <div className="space-y-3">
            <div className="text-[11px] text-slate-500">{labelJenis[aktif.jenis]} · {aktif.id}</div>
            <label className="block text-xs text-slate-400">Nama / judul<input value={aktif.judul} onChange={e => ubahAktif({ judul: e.target.value })} className="mt-1 w-full rounded-lg border border-slate-700 bg-slate-950 px-2 py-2 text-sm text-white" /></label>
            <label className="block text-xs text-slate-400">{aktif.jenis === 'masukan' ? 'Petunjuk masukan' : aktif.jenis === 'gambar' ? 'Alamat gambar' : 'Isi / teks'}<textarea value={aktif.isi} onChange={e => ubahAktif({ isi: e.target.value })} rows={4} className="mt-1 w-full rounded-lg border border-slate-700 bg-slate-950 px-2 py-2 text-sm text-white" /></label>
            <label className="block text-xs text-slate-400">Lebar tampilan<select value={aktif.lebar} onChange={e => ubahAktif({ lebar: e.target.value as KomponenVisual['lebar'] })} className="mt-1 w-full rounded-lg border border-slate-700 bg-slate-950 px-2 py-2 text-sm text-white"><option value="penuh">Penuh</option><option value="otomatis">Otomatis</option></select></label>
            <button onClick={() => { setKomponen(items => items.filter(item => item.id !== terpilih)); setTerpilih(komponen.find(item => item.id !== terpilih)?.id ?? ''); }} className="w-full rounded-lg border border-rose-900 bg-rose-950/40 px-3 py-2 text-xs text-rose-300 hover:bg-rose-950"><Trash2 className="mr-1 inline h-4 w-4" />Hapus komponen</button>
          </div> : <p className="text-xs text-slate-500">Pilih komponen pada kanvas atau susunan layar.</p>}
        </aside>
      </div> : <section className="rounded-2xl border border-slate-800 bg-slate-900 p-4">
        <div className="mb-3 flex flex-wrap items-center justify-between gap-2"><h3 className="text-sm font-bold">Kode aplikasi GUI NUSANTARA</h3><div className="flex gap-2"><button onClick={salinKode} className="rounded-lg bg-slate-800 px-3 py-2 text-xs hover:bg-slate-700"><Copy className="mr-1 inline h-4 w-4" />Salin</button><button onClick={() => unduh(`${nama || 'aplikasi'}.nusantara`, kode, 'text/plain')} className="rounded-lg bg-emerald-600 px-3 py-2 text-xs hover:bg-emerald-500"><Download className="mr-1 inline h-4 w-4" />Unduh Kode</button></div></div>
        <pre className="max-h-[620px] overflow-auto rounded-xl border border-slate-800 bg-slate-950 p-4 text-xs leading-relaxed text-emerald-200"><code>{kode}</code></pre>
        <p className="mt-3 text-xs text-amber-300">Kode yang dihasilkan membangun jendela dan pohon widget melalui modul standar GUI. Untuk menjalankannya, gunakan compiler NUSANTARA beserta adaptor host desktop atau mobile yang sesuai. Pratinjau di studio tetap hanya representasi desain.</p>
      </section>}
      {pesan && <p role="status" className="rounded-lg border border-slate-700 bg-slate-950 px-3 py-2 text-xs text-sky-300">{pesan}</p>}
    </div>
  );
}
