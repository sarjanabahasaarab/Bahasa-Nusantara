import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import { dekripsiArsipAuditNAS, enkripsiArsipAuditNAS, adalahArsipAuditTerenkripsi } from '../../src/host/paket/audit-paket-nas-crypto';

const plain=JSON.stringify({format:'nusantara-nas-audit-archive',versi:1,isi:'rahasia audit'});
const kunci={id:'keychain-test-v1',kunci:randomBytes(32)};
const envelope=enkripsiArsipAuditNAS(plain,kunci);
assert.equal(adalahArsipAuditTerenkripsi(envelope),true);
assert.notEqual(envelope.includes('rahasia audit'),true,'Plaintext tidak boleh terlihat di file arsip.');
assert.equal(dekripsiArsipAuditNAS(envelope,kunci),plain,'Arsip harus kembali identik setelah dekripsi.');
assert.throws(()=>dekripsiArsipAuditNAS(envelope,{id:'keychain-test-v1',kunci:randomBytes(32)}),'Kunci salah harus ditolak oleh autentikasi GCM.');
assert.throws(()=>dekripsiArsipAuditNAS(envelope,{id:'keychain-other',kunci:kunci.kunci}),'ID kunci berbeda harus ditolak.');
const parsed=JSON.parse(envelope); parsed.data=parsed.data.slice(0,-4)+'AAAA';
assert.throws(()=>dekripsiArsipAuditNAS(JSON.stringify(parsed),kunci),'Ciphertext yang diubah harus ditolak.');
assert.throws(()=>enkripsiArsipAuditNAS(plain,{id:'key',kunci:randomBytes(16)}),'Kunci bukan 256-bit harus ditolak.');
assert.throws(()=>dekripsiArsipAuditNAS(envelope,{id:'keychain-test-v1',kunci:new Uint8Array(32)}),'Kunci yang salah harus gagal.');
assert.equal(adalahArsipAuditTerenkripsi(plain),false,'Format arsip lama harus dikenali sebagai legacy.');
console.log('Fase 350: 8 pemeriksaan enkripsi dan autentikasi arsip lulus.');
