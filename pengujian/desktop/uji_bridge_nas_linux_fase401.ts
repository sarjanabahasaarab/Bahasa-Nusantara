import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';

async function utama() {
  const sumber = await readFile('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
  const status = sumber.match(/static gchar \*status_keamanan_nas_linux\(void\) \{([\s\S]*?)\n\}/)?.[1] ?? '';
  assert.ok(status.includes('\\"tersedia\\":false'), 'Host Linux harus menyatakan operasi NAS belum tersedia');
  assert.ok(status.includes('\\"api\\":1'), 'Status keamanan harus memiliki versi kontrak');
  for (const kontrol of ['pemilihBerkasNative','otorisasiAdministrator','auditPersisten','direktoriTerlindungi','trustStoreTerlindungi']) {
    assert.ok(status.includes('\\"' + kontrol + '\\":false'), kontrol + ' harus gagal tertutup');
  }

  const tolak = sumber.match(/static gchar \*tolak_operasi_nas_linux\(const gchar \*operasi\) \{([\s\S]*?)\n\}/)?.[1] ?? '';
  assert.ok(tolak.includes('\\"berhasil\\":false'), 'Operasi NAS harus ditolak oleh host');
  assert.ok(tolak.includes('Tidak ada perubahan sistem'), 'Penolakan harus menjelaskan tidak ada perubahan sistem');
  assert.ok(!/jalankan\s*\(|g_spawn_sync|system\s*\(|exec[lvpe]*\s*\(/.test(tolak), 'Penolakan NAS tidak boleh menjalankan perintah');

  const dispatch = sumber.slice(sumber.indexOf('static void pesan_host'), sumber.indexOf('static const gchar *skrip_bridge'));
  for (const metode of ['status','nasPratinjau','nasPasang','nasHapus']) {
    assert.ok(dispatch.includes('"' + metode + '"'), 'Dispatch host harus mengenali ' + metode);
  }
  assert.ok(dispatch.includes('json_array_get_length(args) == 1'), 'Operasi dengan payload harus membatasi jumlah argumen');

  const bridge = sumber.slice(sumber.indexOf('static const gchar *skrip_bridge'), sumber.indexOf('static gboolean navigasi_diizinkan'));
  for (const kontrak of ['const nas=Object.freeze','pratinjauPemasangan:()=>call','pasang:(input)=>call','hapus:(input)=>call','const status=()=>call','versiApi:1,aplikasi,pengaturan,nas,status']) {
    assert.ok(bridge.includes(kontrak), 'Bridge JavaScript harus mengekspos kontrak ' + kontrak);
  }
  assert.ok(bridge.includes('Object.freeze({pratinjauPemasangan'), 'Objek NAS harus dibekukan');
  assert.ok(bridge.includes('Object.freeze({versiApi:1'), 'Objek API host harus dibekukan');
  console.log('Fase 401 — kontrak bridge NAS Linux aman: LULUS (23 pemeriksaan).');
}
void utama();
