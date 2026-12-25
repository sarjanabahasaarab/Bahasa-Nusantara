import React, { useCallback, useEffect, useState } from 'react';
import {
  AdapterPengaturanNative,
  buatAdapterPengaturanNative,
  type HostNusantaraNative,
} from './settings/adapter-pengaturan-native';
import {
  LayananPengaturanDesktop,
  type NilaiPengaturan,
  type PengaturanKunci,
} from './settings/layanan-pengaturan';

type ModulNative = 'koneksi' | 'sesi-keamanan' | 'profil' | 'volume-ui' | 'skala-layar' | 'kecerahan-layar';
type NilaiTersimpan = Partial<Record<PengaturanKunci, NilaiPengaturan>>;

const LABEL: Record<PengaturanKunci, string> = {
  wifi: 'Wi-Fi',
  bluetooth: 'Bluetooth',
  volume: 'Volume',
  mute: 'Bisukan audio',
  'mute-mikrofon': 'Bisukan mikrofon',
  kecerahan: 'Kecerahan layar',
  'kunci-layar': 'Kunci layar otomatis',
  notifikasi: 'Notifikasi',
  'skala-tampilan': 'Skala tampilan',
  'nama-pengguna': 'Nama pengguna',
};

const KUNCI_MODUL: Record<ModulNative, PengaturanKunci[]> = {
  koneksi: ['wifi', 'bluetooth'],
  'sesi-keamanan': ['kunci-layar', 'notifikasi'],
  profil: ['nama-pengguna'],
  'volume-ui': ['volume', 'mute', 'mute-mikrofon'],
  'skala-layar': ['skala-tampilan'],
  'kecerahan-layar': ['kecerahan'],
};

const PILIHAN_SKALA = ['90%', '100%', '110%', '125%'];

function buatLayanan(): LayananPengaturanDesktop {
  const kandidat = typeof window !== 'undefined'
    ? window.nusantaraNative as HostNusantaraNative | undefined
    : undefined;
  const adapter: AdapterPengaturanNative | undefined = buatAdapterPengaturanNative(kandidat);
  return new LayananPengaturanDesktop(adapter);
}

/**
 * Panel ini hanya menampilkan kontrol yang diumumkan host dan dibaca kembali.
 * Tanpa backend native, semua kontrol tetap nonaktif dan tidak menyimpan
 * preferensi palsu di browser.
 */
export default function PanelPengaturanNative({ modulId }: { modulId: ModulNative }) {
    const kunci = KUNCI_MODUL[modulId];
  const [kapabilitas, setKapabilitas] = useState<Partial<Record<PengaturanKunci, boolean>>>({});
  const [nilai, setNilai] = useState<NilaiTersimpan>({});
  const [pesan, setPesan] = useState('Memeriksa layanan native…');
  const [memuat, setMemuat] = useState(true);
  const [menyimpan, setMenyimpan] = useState<PengaturanKunci | null>(null);
  const [galat, setGalat] = useState<Record<string, string>>({});

  const muat = useCallback(async () => {
    setMemuat(true);
    setGalat({});
    const layanan = buatLayanan();
    const tersedia = await layanan.kapabilitas();
    setKapabilitas(tersedia);
    const hasil = await Promise.all(kunci.map(async item => ({
      kunci: item,
      hasil: tersedia[item] === true ? await layanan.baca(item) : undefined,
    })));
    const berikutnya: NilaiTersimpan = {};
    const masalah: Record<string, string> = {};
    for (const item of hasil) {
      if (item.hasil?.berhasil) berikutnya[item.kunci] = item.hasil.nilai;
      else if (item.hasil && !item.hasil.berhasil) masalah[item.kunci] = item.hasil.pesan;
    }
    setNilai(berikutnya);
    setGalat(masalah);
    setPesan(kunci.some(item => tersedia[item] === true)
      ? 'Kapabilitas dibaca dari host native. Perubahan hanya dilakukan setelah diterapkan.'
      : 'Host belum menyediakan backend native untuk pengaturan pada bagian ini.');
    setMemuat(false);
  }, [kunci]);

  useEffect(() => { void muat(); }, [muat]);

  const ubah = (item: PengaturanKunci, value: NilaiPengaturan) => {
    setNilai(current => ({ ...current, [item]: value }));
  };

  const terapkan = async (item: PengaturanKunci) => {
    const value = nilai[item];
    if (value === undefined) return;
    setMenyimpan(item);
    setGalat(current => ({ ...current, [item]: '' }));
    const hasil = await buatLayanan().terapkan(item, value);
    if (hasil.berhasil) {
      setNilai(current => ({ ...current, [item]: hasil.nilai }));
      setGalat(current => ({ ...current, [item]: '' }));
    } else {
      setGalat(current => ({ ...current, [item]: hasil.pesan }));
    }
    setMenyimpan(null);
  };

  return <section className="nsp-native-controls" aria-label="Kontrol pengaturan native">
    <div className="nsp-native-controls-status" role="status">
      <b>{memuat ? 'Memeriksa…' : 'Status layanan'}</b>
      <span>{pesan}</span>
      <button type="button" onClick={() => void muat()} disabled={memuat || menyimpan !== null}>Muat ulang</button>
    </div>
    <div className="nsp-native-controls-list">
      {kunci.map(item => {
        const didukung = kapabilitas[item] === true;
        const value = nilai[item];
        return <article className="nsp-native-control" key={item}>
          <div className="nsp-native-control-copy">
            <b>{LABEL[item]}</b>
            <small>{didukung ? 'Didukung oleh host' : 'Backend native belum tersedia'}</small>
            {galat[item] && <small role="alert">{galat[item]}</small>}
          </div>
          <div className="nsp-native-control-input">
            {item === 'wifi' || item === 'bluetooth' || item === 'mute' || item === 'mute-mikrofon' || item === 'kunci-layar' || item === 'notifikasi'
              ? <label><input type="checkbox" checked={value === true} disabled={!didukung || value === undefined || memuat || menyimpan !== null}
                  onChange={event => ubah(item, event.target.checked)}/><span>{value === true ? 'Aktif' : 'Nonaktif'}</span></label>
              : item === 'volume' || item === 'kecerahan'
                ? <label><input type="range" min="0" max="100" step="1" value={typeof value === 'number' ? value : 0}
                    disabled={!didukung || typeof value !== 'number' || memuat || menyimpan !== null}
                    onChange={event => ubah(item, Number(event.target.value))}/><span>{typeof value === 'number' ? value + '%' : '—'}</span></label>
                : item === 'skala-tampilan'
                  ? <select value={typeof value === 'string' ? value : ''} disabled={!didukung || typeof value !== 'string' || memuat || menyimpan !== null}
                      onChange={event => ubah(item, event.target.value)}>
                      <option value="" disabled>Belum dibaca</option>
                      {PILIHAN_SKALA.map(option => <option key={option} value={option}>{option}</option>)}
                    </select>
                  : <input type="text" value={typeof value === 'string' ? value : ''} maxLength={40}
                      disabled={!didukung || typeof value !== 'string' || memuat || menyimpan !== null}
                      onChange={event => ubah(item, event.target.value)} aria-label={LABEL[item]}/>}
            <button type="button" onClick={() => void terapkan(item)}
              disabled={!didukung || value === undefined || memuat || menyimpan !== null}>
              {menyimpan === item ? 'Menerapkan…' : 'Terapkan'}
            </button>
          </div>
        </article>;
      })}
    </div>
    <p className="nsp-native-controls-note">Kontrol yang tidak didukung tetap terkunci. Status berhasil hanya ditampilkan setelah host native mengonfirmasi hasil penerapan.</p>
  </section>;
}
