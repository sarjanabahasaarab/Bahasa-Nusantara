export type JenisKomponenVisual = 'teks' | 'tombol' | 'masukan' | 'gambar' | 'kartu';

export interface KomponenVisual {
  id: string;
  jenis: JenisKomponenVisual;
  judul: string;
  isi: string;
  lebar: 'penuh' | 'otomatis';
}

export interface ProyekVisual {
  versi: 1;
  nama: string;
  komponen: KomponenVisual[];
}

export const KOMPONEN_AWAL: KomponenVisual[] = [
  { id: 'teks-1', jenis: 'teks', judul: 'Judul aplikasi', isi: 'Selamat datang di NUSANTARA', lebar: 'penuh' },
  { id: 'kartu-1', jenis: 'kartu', judul: 'Kartu informasi', isi: 'Aplikasi ini dibuat dengan perancang visual NUSANTARA.', lebar: 'penuh' },
  { id: 'tombol-1', jenis: 'tombol', judul: 'Tombol', isi: 'Mulai sekarang', lebar: 'otomatis' },
];

export function buatIdKomponen(jenis: JenisKomponenVisual, urutan: number): string {
  return `${jenis}-${urutan}`;
}

export function buatKodeNusantara(proyek: ProyekVisual): string {
  const aman = (teks: string) => JSON.stringify(teks);
  const komentar = (teks: string) => teks.replace(/[\r\n\u0000-\u001f]+/g, ' ');
  const baris = [
    `program ${proyek.nama.replace(/[^A-Za-z0-9_]/g, '') || 'AplikasiBaru'}`,
    '',
    '// Kode antarmuka yang dihasilkan Perancang Visual NUSANTARA',
    'mulai',
  ];
  for (const komponen of proyek.komponen) {
    if (komponen.jenis === 'teks') {
      baris.push(`    tampilkan(${aman(komponen.isi)}) // ${komentar(komponen.judul)}`);
    } else if (komponen.jenis === 'tombol') {
      baris.push(`    // Tombol: ${komentar(komponen.judul)} — aksi: ${komentar(komponen.isi)}`);
    } else if (komponen.jenis === 'masukan') {
      baris.push(`    // Masukan: ${komponen.judul} — petunjuk: ${komentar(komponen.isi)}`);
    } else if (komponen.jenis === 'gambar') {
      baris.push(`    // Gambar: ${komponen.judul} — sumber: ${komentar(komponen.isi)}`);
    } else {
      baris.push(`    // Kartu: ${komponen.judul} — isi: ${komentar(komponen.isi)}`);
    }
  }
  baris.push('selesai', '');
  return baris.join('\n');
}

export function validasiProyekVisual(nilai: unknown): nilai is ProyekVisual {
  if (!nilai || typeof nilai !== 'object') return false;
  const proyek = nilai as Partial<ProyekVisual>;
  if (proyek.versi !== 1 || typeof proyek.nama !== 'string' || !Array.isArray(proyek.komponen)) return false;
  return proyek.komponen.every((item) =>
    !!item &&
    typeof item.id === 'string' &&
    ['teks', 'tombol', 'masukan', 'gambar', 'kartu'].includes(item.jenis) &&
    typeof item.judul === 'string' &&
    typeof item.isi === 'string' &&
    ['penuh', 'otomatis'].includes(item.lebar)
  );
}
