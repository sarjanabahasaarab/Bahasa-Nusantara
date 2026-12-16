import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { validasiKonfigurasiCPU, validasiKonteksCPU, buatKonteksCPU } from '../src/cpu.js';

const konfigurasi = JSON.parse(fs.readFileSync(new URL('../konfigurasi/arsitektur-cpu.json', import.meta.url), 'utf8'));
const registerKosong = (arsitektur) => Object.fromEntries(konfigurasi.register[arsitektur].map(n => [n, 0]));
const konteks = (ubah = {}) => ({
  arsitektur: 'x86_64', mode: 'kernel', tingkatHakAkses: 'Ring 0',
  idCpu: 'cpu-0', penunjukInstruksi: 4096, penunjukStack: 8192,
  flags: 2, interupsiAktif: false, sedangSerahKendali: true,
  register: registerKosong('x86_64'), ...ubah
});

test('konfigurasi CPU utama valid', () => assert.equal(validasiKonfigurasiCPU(konfigurasi).valid, true));
test('konfigurasi null ditolak', () => assert.equal(validasiKonfigurasiCPU(null).valid, false));
test('arsitektur tak dikenal ditolak', () => assert.equal(validasiKonfigurasiCPU({...konfigurasi, arsitekturDidukung:['riscv64']}).valid, false));
test('arsitektur duplikat ditolak', () => assert.equal(validasiKonfigurasiCPU({...konfigurasi, arsitekturDidukung:['x86_64','x86_64']}).valid, false));
test('aturan stack yang salah ditolak', () => assert.equal(validasiKonfigurasiCPU({...konfigurasi, aturan:{...konfigurasi.aturan, selarasStackByte:8}}).valid, false));
test('register duplikat ditolak', () => assert.equal(validasiKonfigurasiCPU({...konfigurasi, register:{...konfigurasi.register, x86_64:['rax','rax']}}).valid, false));
test('konteks x86 kernel valid', () => assert.equal(validasiKonteksCPU(konteks(), konfigurasi).valid, true));
test('konteks aarch64 pengguna valid', () => assert.equal(validasiKonteksCPU(konteks({arsitektur:'aarch64',mode:'pengguna',tingkatHakAkses:'EL0',register:registerKosong('aarch64')}), konfigurasi).valid, true));
test('arsitektur konteks tidak didukung ditolak', () => assert.equal(validasiKonteksCPU(konteks({arsitektur:'riscv64'}), konfigurasi).valid, false));
test('mode tidak dikenal ditolak', () => assert.equal(validasiKonteksCPU(konteks({mode:'admin'}), konfigurasi).valid, false));
test('tingkat hak akses tidak cocok ditolak', () => assert.equal(validasiKonteksCPU(konteks({tingkatHakAkses:'Ring 3'}), konfigurasi).valid, false));
test('penunjuk instruksi negatif ditolak', () => assert.equal(validasiKonteksCPU(konteks({penunjukInstruksi:-1}), konfigurasi).valid, false));
test('stack tidak selaras ditolak', () => assert.equal(validasiKonteksCPU(konteks({penunjukStack:8193}), konfigurasi).valid, false));
test('flags bukan bilangan aman ditolak', () => assert.equal(validasiKonteksCPU(konteks({flags:Number.MAX_SAFE_INTEGER+1}), konfigurasi).valid, false));
test('interupsi wajib nonaktif saat serah kendali', () => assert.equal(validasiKonteksCPU(konteks({interupsiAktif:true}), konfigurasi).valid, false));
test('identitas CPU kosong ditolak', () => assert.equal(validasiKonteksCPU(konteks({idCpu:' '}), konfigurasi).valid, false));
test('register wajib yang hilang ditolak', () => assert.equal(validasiKonteksCPU(konteks({register:{rax:0}}), konfigurasi).valid, false));
test('jenis peristiwa tak dikenal ditolak', () => assert.equal(validasiKonteksCPU(konteks({peristiwa:{jenis:'acak'}}), konfigurasi).valid, false));
test('pembuatan konteks menghasilkan status tervalidasi', () => {
  const hasil = buatKonteksCPU({arsitektur:'x86_64',mode:'kernel',idCpu:'cpu-0',penunjukInstruksi:4096,penunjukStack:8192,register:registerKosong('x86_64'),konfigurasi});
  assert.equal(hasil.valid, true);
  assert.equal(hasil.tingkatHakAkses, 'Ring 0');
});
