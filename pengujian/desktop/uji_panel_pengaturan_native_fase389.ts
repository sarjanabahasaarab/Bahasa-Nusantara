import { buatHostAPIv1, type HostAPIv1 } from '../../src/host/host-api-v1';
import { jalankanPermintaanHostAPIV1 } from '../../src/host/router-host-api-v1';
import { buatHostPengaturan } from '../../src/host/pengaturan/host-layanan-pengaturan';
import {
  buatAdapterPengaturanNative,
  type HostNusantaraNative,
} from '../../src/desktop/settings/adapter-pengaturan-native';
import { LayananPengaturanDesktop } from '../../src/desktop/settings/layanan-pengaturan';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}

async function main(): Promise<void> {
  const nilai: Record<string, boolean | number | string> = { wifi: true, volume: 35 };
  let jumlahTerapkan = 0;
  const backend = {
    async kapabilitas() { return { wifi: true, volume: true }; },
    async baca(kunci: 'wifi' | 'volume') {
      return { berhasil: true as const, nilai: nilai[kunci] };
    },
    async terapkan(kunci: 'wifi' | 'volume', value: boolean | number | string) {
      jumlahTerapkan++;
      nilai[kunci] = value;
      return { berhasil: true as const, nilai: value };
    },
  };
  const modulPengaturan = buatHostPengaturan(backend, () => true).pengaturan;
  const api: HostAPIv1 = buatHostAPIv1({ pengaturan: modulPengaturan });

  const rpc = async (metode: string, argumen: unknown[] = []) => {
    const respons = await jalankanPermintaanHostAPIV1(api, {
      tipe: 'host:permintaan', id: 'fase389', layanan: 'pengaturan', metode, argumen,
    });
    if (!respons.berhasil) throw new Error(respons.galat);
    return respons.data;
  };
  const jembatan = {
    versiApi: 1 as const,
    aplikasi: api.aplikasi,
    pengaturan: {
      bacaKapabilitas: () => rpc('bacaKapabilitas'),
      baca: (kunci: string) => rpc('baca', [kunci]),
      terapkan: (kunci: string, value: boolean | number | string) => rpc('terapkan', [kunci, value]),
    },
  };

  const adapter = buatAdapterPengaturanNative(jembatan as HostNusantaraNative);
  pastikan(!!adapter, 'Adapter harus menerima jembatan host v1 yang valid.');
  const layanan = new LayananPengaturanDesktop(adapter);

  const kapabilitas = await layanan.kapabilitas();
  pastikan(kapabilitas.wifi === true && kapabilitas.volume === true, 'Kapabilitas native harus diteruskan melalui RPC.');
  pastikan(kapabilitas.bluetooth !== true, 'Fitur yang tidak diumumkan host tidak boleh dianggap tersedia.');

  const wifi = await layanan.baca('wifi');
  pastikan(wifi.berhasil && wifi.nilai === true, 'Nilai Wi-Fi harus dibaca dari backend host.');

  const ubahVolume = await layanan.terapkan('volume', 72);
  pastikan(ubahVolume.berhasil && ubahVolume.nilai === 72 && nilai.volume === 72, 'Perubahan volume harus dikonfirmasi backend.');

  const bluetooth = await layanan.terapkan('bluetooth', true);
  pastikan(!bluetooth.berhasil && bluetooth.kode === 'TIDAK_DIDUKUNG', 'Kontrol tanpa kapabilitas harus tetap terkunci.');

  const volumeTidakValid = await layanan.terapkan('volume', 101);
  pastikan(!volumeTidakValid.berhasil && volumeTidakValid.kode === 'NILAI_TIDAK_VALID', 'Nilai di luar rentang harus ditolak sebelum backend.');
  pastikan(jumlahTerapkan === 1, 'Backend hanya boleh menerima satu perubahan yang valid.');

  console.log('Fase 389: 7 pemeriksaan integrasi panel Pengaturan native lulus.');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
