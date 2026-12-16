import { AdaptorAndroidMobile } from '../../src/mobile/native/adapters/android_adapter';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}

async function main(): Promise<void> {
  const host = globalThis as typeof globalThis & {
    NusantaraPushBridge?: { daftarkan?: (id: string) => void; hapusPendaftaran?: (id: string) => void };
    __nusantaraNativePushResult?: (id: string, hasil: any) => void;
  };
  const bridgeLama = host.NusantaraPushBridge;
  const callbackLama = host.__nusantaraNativePushResult;
  try {
    const adaptor = new AdaptorAndroidMobile();
    host.NusantaraPushBridge = {
      daftarkan: (id) => host.__nusantaraNativePushResult?.(id, {
        sukses: true, provider: 'fcm', token: 'token-fcm-asli-dari-provider'
      }),
      hapusPendaftaran: (id) => host.__nusantaraNativePushResult?.(id, { sukses: true, provider: 'fcm' })
    };
    const daftar = await adaptor.daftarkanPush();
    pastikan(daftar.sukses && daftar.data?.provider === 'fcm', 'Token FCM asli harus diteruskan melalui adapter.');
    pastikan(daftar.data?.token === 'token-fcm-asli-dari-provider', 'Nilai token harus dipertahankan persis.');
    const hapus = await adaptor.hapusPendaftaranPush();
    pastikan(hapus.sukses, 'Pencabutan FCM sukses harus diteruskan.');

    const adaptorKedua = new AdaptorAndroidMobile();
    host.NusantaraPushBridge.daftarkan = (id) => setTimeout(() => host.__nusantaraNativePushResult?.(id, { sukses: true, provider: 'fcm', token: `token-paralel-${id}` }), 0);
    const [paralelA, paralelB] = await Promise.all([adaptor.daftarkanPush(), adaptorKedua.daftarkanPush()]);
    pastikan(paralelA.sukses && paralelB.sukses, 'Callback dua instance adapter tidak boleh saling menimpa.');
    pastikan(paralelA.data?.token !== paralelB.data?.token, 'Setiap operasi menerima token miliknya sendiri.');

    host.NusantaraPushBridge.daftarkan = (id) => host.__nusantaraNativePushResult?.(id, {
      sukses: false, kodeGalat: 'FIREBASE_BELUM_DIKONFIGURASI', pesan: 'Firebase belum dikonfigurasi.'
    });
    const gagal = await adaptor.daftarkanPush();
    pastikan(!gagal.sukses && gagal.kodeGalat === 'FIREBASE_BELUM_DIKONFIGURASI',
      'Galat konfigurasi Firebase tidak boleh berubah menjadi sukses.');

    host.NusantaraPushBridge.daftarkan = (id) => host.__nusantaraNativePushResult?.(id, {
      sukses: true, provider: 'apns', token: 'token-salah-platform'
    });
    const salahProvider = await adaptor.daftarkanPush();
    pastikan(!salahProvider.sukses && salahProvider.status === 'kesalahan_konfigurasi',
      'Adapter Android harus menolak token APNs.');

    delete host.NusantaraPushBridge;
    const tanpaBridge = await adaptor.daftarkanPush();
    pastikan(!tanpaBridge.sukses && tanpaBridge.status === 'tidak_didukung',
      'Adapter harus gagal tertutup jika bridge native tidak tersedia.');
    console.log('[LULUS] 6 pemeriksaan adapter FCM Android');
  } finally {
    if (bridgeLama) host.NusantaraPushBridge = bridgeLama;
    else delete host.NusantaraPushBridge;
    if (callbackLama) host.__nusantaraNativePushResult = callbackLama;
    else delete host.__nusantaraNativePushResult;
  }
}
main().catch((error) => { console.error(error); process.exitCode = 1; });
