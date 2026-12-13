import {
  jalankanPermintaanHostAPIV1,
  statusHostAPIV1,
} from '../../src/host/router-host-api-v1';
import type { HostAPIv1 } from '../../src/host/host-api-v1';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}

async function main(): Promise<void> {
  let daftarDipanggil = 0;
  let bacaDipanggil = 0;
  let terapkanDipanggil = 0;
  const api: HostAPIv1 = {
    versiApi: 1,
    aplikasi: {
      async listar() {
        daftarDipanggil++;
        return { berhasil: true, aplikasi: [{ id: 'editor', nama: 'Editor', versi: '1.0.0', ukuranByte: null, sumber: 'uji', status: 'tidak-diketahui' as const, izin: [] }] };
      },
    },
    pengaturan: {
      async bacaKapabilitas() { return { jaringan: true }; },
      async baca(kunci: string) { bacaDipanggil++; return { kunci, nilai: 'aktif' }; },
      async terapkan(kunci: string, nilai: boolean | number | string) {
        terapkanDipanggil++;
        return { kunci, nilai, diterapkan: true };
      },
    },
  };

  const status = statusHostAPIV1(api);
  pastikan(status.tersedia && status.aplikasi && status.pengaturan.terapkan, 'Status API harus mencerminkan layanan yang tersedia');

  const daftar = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_1', layanan: 'aplikasi', metode: 'listar', argumen: [],
  });
  pastikan(daftar.berhasil && daftarDipanggil === 1, 'aplikasi.listar harus dapat dipanggil');

  const kapabilitas = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_2', layanan: 'pengaturan', metode: 'bacaKapabilitas', argumen: [],
  });
  pastikan(kapabilitas.berhasil, 'pengaturan.bacaKapabilitas harus dapat dipanggil');

  const baca = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_3', layanan: 'pengaturan', metode: 'baca', argumen: ['jaringan.dns'],
  });
  pastikan(baca.berhasil && bacaDipanggil === 1, 'pengaturan.baca dengan kunci valid harus dipanggil');

  const terapkan = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_4', layanan: 'pengaturan', metode: 'terapkan', argumen: ['jaringan.dns', true],
  });
  pastikan(terapkan.berhasil && terapkanDipanggil === 1, 'pengaturan.terapkan dengan nilai primitif harus dipanggil');

  const metodeBebas = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_5', layanan: 'aplikasi', metode: 'constructor', argumen: [],
  });
  pastikan(!metodeBebas.berhasil && daftarDipanggil === 1, 'Metode bebas tidak boleh dieksekusi');

  const kunciBerbahaya = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_6', layanan: 'pengaturan', metode: 'baca', argumen: ['../rahasia'],
  });
  pastikan(!kunciBerbahaya.berhasil && bacaDipanggil === 1, 'Kunci pengaturan traversal harus ditolak');

  const nilaiObjek = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'uji_7', layanan: 'pengaturan', metode: 'terapkan', argumen: ['jaringan.dns', { shell: true }],
  });
  pastikan(!nilaiObjek.berhasil && terapkanDipanggil === 1, 'Objek bebas tidak boleh diteruskan sebagai nilai pengaturan');

  const tanpaHost = await jalankanPermintaanHostAPIV1(null, {
    tipe: 'host:permintaan', id: 'uji_8', layanan: 'aplikasi', metode: 'listar', argumen: [],
  });
  pastikan(!tanpaHost.berhasil, 'Permintaan tanpa host harus gagal tertutup');

  const idTidakValid = await jalankanPermintaanHostAPIV1(api, {
    tipe: 'host:permintaan', id: 'bad id', layanan: 'aplikasi', metode: 'listar', argumen: [],
  });
  pastikan(!idTidakValid.berhasil, 'ID korelasi tidak valid harus ditolak');

  console.log('Fase 385: 9 pemeriksaan router Host API v1 lulus.');
}

main().catch((err) => {
  console.error(err);
  process.exitCode = 1;
});
