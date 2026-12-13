import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';

async function utama() {
  const source = await readFile('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
  const start = source.indexOf('static gchar *periksa_trust_store_native');
  const end = source.indexOf('static gboolean id_valid', start);
  assert.ok(start >= 0 && end > start, 'Host harus memiliki pemeriksa trust store native');
  const fn = source.slice(start, end);
  for (const item of [
    '"/etc/nusantara/trust.d"', 'O_DIRECTORY', 'O_NOFOLLOW',
    'fstat(dfd, &ds)', 'ds.st_uid != 0', '(ds.st_mode & 0022)',
    'fdopendir(dfd)', 'openat(dirfd(dir)', 'S_ISREG(st.st_mode)',
    'st.st_uid == 0', 'st.st_size == 32', 'O_NOFOLLOW',
    'dibaca != 32', '"Ed25519"', '"jumlahKunci"'
  ]) assert.ok(fn.includes(item), 'Trust store wajib memeriksa: ' + item);
  assert.ok(fn.includes('jumlah == 0'), 'Trust store kosong harus ditolak');
  assert.ok(!fn.includes('mkdir') && !fn.includes('g_mkdir'), 'Host tidak boleh membuat trust store otomatis');
  const dispatch = source.slice(source.indexOf('static void pesan_host'), source.indexOf('static const gchar *skrip_bridge'));
  assert.ok(dispatch.includes('"periksaTrustStore"'), 'Metode pemeriksaan trust store harus masuk allowlist');
  const bridge = source.slice(source.indexOf('static const gchar *skrip_bridge'), source.indexOf('static gboolean navigasi_diizinkan'));
  assert.ok(bridge.includes("periksaTrustStore:()=>call('periksaTrustStore')"), 'Bridge keamanan harus menyediakan pemeriksaan trust store');
  assert.ok(bridge.includes('keamanan,status'), 'Objek keamanan harus diekspos di API host');
  console.log('Fase 409 — pemeriksaan trust store Linux terlindungi: LULUS (18 pemeriksaan statis).');
}
void utama();
