import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';

async function utama() {
  const source = await readFile('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
  const start = source.indexOf('static gchar *verifikasi_paket_native');
  const end = source.indexOf('static gboolean id_valid', start);
  assert.ok(start >= 0 && end > start, 'Host harus memiliki pemeriksa paket native');
  const fn = source.slice(start, end);
  for (const item of [
    'gtk_file_chooser_dialog_new', 'GTK_FILE_CHOOSER_ACTION_OPEN',
    'gtk_file_chooser_set_local_only', 'O_NOFOLLOW', 'O_CLOEXEC',
    'fstat(fd, &awal)', 'S_ISREG(awal.st_mode)',
    'g_checksum_new(G_CHECKSUM_SHA256)', 'g_checksum_update',
    'awal.st_ino != akhir.st_ino', 'total != (guint64)awal.st_size',
    'berkasDipilihNative', 'ukuranByte', 'sha256'
  ]) assert.ok(fn.includes(item), 'Pemeriksa native wajib memiliki kontrol: ' + item);
  assert.ok(!fn.includes('g_file_get_path'), 'Tidak boleh mengandalkan jalur dari renderer');
  assert.ok(!fn.includes('system(') && !fn.includes('g_spawn_sync'), 'Pemeriksaan hash tidak boleh menjalankan shell/perintah');
  const dispatch = source.slice(source.indexOf('static void pesan_host'), source.indexOf('static const gchar *skrip_bridge'));
  assert.ok(dispatch.includes('"nasVerifikasiPaket"'), 'Host harus mendaftarkan metode verifikasi paket');
  const bridge = source.slice(source.indexOf('static const gchar *skrip_bridge'), source.indexOf('static gboolean navigasi_diizinkan'));
  assert.ok(bridge.includes("verifikasiPaket:()=>call('nasVerifikasiPaket')"), 'Bridge harus menyediakan pemilih paket native');
  console.log('Fase 408 — pemilih paket native dan SHA-256: LULUS (18 pemeriksaan statis).');
}
void utama();
