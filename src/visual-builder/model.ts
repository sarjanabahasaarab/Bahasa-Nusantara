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
  const namaDasar = proyek.nama.trim().replace(/[^A-Za-z0-9_]/g, '') || 'Baru';
  const namaProgram = /^[A-Za-z_]/.test(namaDasar) ? namaDasar : `Aplikasi${namaDasar}`;
  const baris: string[] = [
    'gunakan "gui" sebagai ui',
    '',
  ];

  proyek.komponen.forEach((komponen, indeks) => {
    if (komponen.jenis === 'tombol') {
      baris.push(
        `fungsi saatKlikKomponen${indeks + 1}()`,
        'mulai',
        `    tampilkan(${aman(`Tombol ${komponen.judul} ditekan`)})`,
        'selesai',
        ''
      );
    }
  });

  baris.push(
    `program ${namaProgram}`,
    'mulai',
    `    aplikasi : peta = ui.buatAplikasi({ id: ${aman(`id.nusantara.${namaProgram.toLowerCase()}`)}, nama: ${aman(proyek.nama || 'Aplikasi NUSANTARA')}, temaAwal: "sistem" })`,
    `    jendela : peta = aplikasi.buatJendela({ judul: ${aman(proyek.nama || 'Aplikasi NUSANTARA')}, lebar: 900, tinggi: 650 })`,
    '    wadah : peta = ui.buatKolom([], { jarak: 10 })',
  );

  proyek.komponen.forEach((komponen, indeks) => {
    const nomor = indeks + 1;
    const id = aman(`visual_${nomor}_${komponen.id.replace(/[^A-Za-z0-9_-]/g, '_')}`);
    const gaya = komponen.lebar === 'penuh' ? ', { id: ' + id + ', gaya: { lebar: "100%" } }' : ', { id: ' + id + ' }';
    if (komponen.jenis === 'teks') {
      baris.push(`    komponen${nomor} : peta = ui.buatLabel(${aman(komponen.isi)}${gaya})`);
      baris.push(`    wadah.tambahAnak(komponen${nomor})`);
    } else if (komponen.jenis === 'tombol') {
      baris.push(`    komponen${nomor} : peta = ui.buatTombol(${aman(komponen.isi)}, saatKlikKomponen${nomor}${gaya})`);
      baris.push(`    wadah.tambahAnak(komponen${nomor})`);
    } else if (komponen.jenis === 'masukan') {
      baris.push(`    komponen${nomor} : peta = ui.buatInputTeks(${aman(komponen.isi)}${gaya})`);
      baris.push(`    wadah.tambahAnak(komponen${nomor})`);
    } else if (komponen.jenis === 'gambar') {
      baris.push(\`    komponen\${nomor} : peta = ui.buatGambar(\${aman(komponen.isi)}, { id: \${id}, teksAlt: \${aman(komponen.judul)}, gaya: { lebar: "100%" } })\`);
      baris.push(`    wadah.tambahAnak(komponen${nomor})`);
    } else {
      baris.push(
        `    kartu${nomor} : peta = ui.buatKolom([], { id: ${id} })`,
        `    judulKartu${nomor} : peta = ui.buatLabel(${aman(komponen.judul)})`,
        `    isiKartu${nomor} : peta = ui.buatLabel(${aman(komponen.isi)})`,
        `    kartu${nomor}.tambahAnak(judulKartu${nomor})`,
        `    kartu${nomor}.tambahAnak(isiKartu${nomor})`,
        `    wadah.tambahAnak(kartu${nomor})`
      );
    }
  });

  baris.push('    jendela.setKonten(wadah)', '    aplikasi.jalankan()', 'selesai', '');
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
