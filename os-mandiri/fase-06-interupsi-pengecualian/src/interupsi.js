const JENIS_X86 = new Set(['pengecualian', 'interupsi-eksternal', 'interupsi-perangkat-lunak']);
const IZIN_TUJUAN = new Set(['ring0', 'ring3', 'el1', 'el0']);
const KELAS_ARM = new Set(['sinkron', 'irq', 'fiq', 'serror']);
const TINGKAT_ARM = new Set(['el0', 'el1']);

function hasil(errors = [], data = {}) {
  return { valid: errors.length === 0, errors, ...data };
}

export function validasiKonfigurasiX86(daftar, jumlahVektor = 256) {
  const errors = [];
  if (!Array.isArray(daftar) || daftar.length === 0) return hasil(['Daftar gerbang IDT harus berupa array yang tidak kosong.']);
  if (!Number.isInteger(jumlahVektor) || jumlahVektor !== 256) errors.push('Jumlah vektor x86_64 harus 256.');
  const seen = new Set();
  for (const item of daftar) {
    if (!item || !Number.isInteger(item.vektor) || item.vektor < 0 || item.vektor > 255) { errors.push('Nomor vektor x86_64 harus berada pada rentang 0–255.'); continue; }
    if (seen.has(item.vektor)) errors.push(`Vektor duplikat: ${item.vektor}.`);
    seen.add(item.vektor);
    if (!JENIS_X86.has(item.jenis)) errors.push(`Jenis kejadian tidak dikenal pada vektor ${item.vektor}.`);
    if (typeof item.handler !== 'string' || !/^[a-z][a-z0-9-]{1,63}$/.test(item.handler)) errors.push(`Identitas handler tidak valid pada vektor ${item.vektor}.`);
    if (!IZIN_TUJUAN.has(item.tingkatTujuan) || !['ring0', 'ring3'].includes(item.tingkatTujuan)) errors.push(`Tingkat tujuan x86 tidak valid pada vektor ${item.vektor}.`);
    if (!Number.isInteger(item.prioritas) || item.prioritas < 0 || item.prioritas > 255) errors.push(`Prioritas harus 0–255 pada vektor ${item.vektor}.`);
    if (typeof item.memilikiKodeKesalahan !== 'boolean') errors.push(`Metadata kode kesalahan wajib boolean pada vektor ${item.vektor}.`);
    if (item.jenis === 'pengecualian' && item.vektor > 31) errors.push(`Pengecualian CPU x86 harus memakai vektor 0–31: ${item.vektor}.`);
    if (item.jenis === 'interupsi-eksternal' && item.vektor < 32) errors.push(`Interupsi eksternal x86 harus memakai vektor 32–255: ${item.vektor}.`);
    if (item.jenis === 'pengecualian' && item.vektor === 14 && !item.memilikiKodeKesalahan) errors.push('Kesalahan halaman (vektor 14) harus menandai kode kesalahan.');
    if (item.jenis === 'pengecualian' && item.vektor === 0 && item.memilikiKodeKesalahan) errors.push('Pembagian nol (vektor 0) tidak memiliki kode kesalahan.');
    if (typeof item.aktif !== 'boolean') errors.push(`Status aktif wajib boolean pada vektor ${item.vektor}.`);
    if (typeof item.bolehBersarang !== 'boolean') errors.push(`Kebijakan bersarang wajib boolean pada vektor ${item.vektor}.`);
    if (item.jenis === 'interupsi-eksternal' && typeof item.sumber !== 'string') errors.push(`Sumber interupsi eksternal wajib diisi pada vektor ${item.vektor}.`);
    if (item.jenis === 'interupsi-eksternal' && typeof item.wajibEoi !== 'boolean') errors.push(`Kebijakan EOI wajib boolean pada vektor ${item.vektor}.`);
  }
  return hasil(errors, { jumlahDiperiksa: daftar.length, arsitektur: 'x86_64', model: 'metadata-gerbang-idt' });
}

export function validasiKonfigurasiArm(daftar) {
  const errors = [];
  if (!Array.isArray(daftar) || daftar.length === 0) return hasil(['Daftar vektor pengecualian AArch64 harus tidak kosong.']);
  const seen = new Set();
  for (const item of daftar) {
    if (!item || !KELAS_ARM.has(item.kelas)) { errors.push('Kelas pengecualian AArch64 tidak dikenal.'); continue; }
    if (!TINGKAT_ARM.has(item.tingkatAsal) || !TINGKAT_ARM.has(item.tingkatTujuan)) errors.push('Tingkat asal dan tujuan harus EL0 atau EL1.');
    if (item.tingkatTujuan !== 'el1') errors.push('Kontrak kernel NUSANTARA OS mengarahkan pengecualian ke EL1.');
    if (typeof item.handler !== 'string' || !/^[a-z][a-z0-9-]{1,63}$/.test(item.handler)) errors.push('Identitas handler AArch64 tidak valid.');
    if (!Number.isInteger(item.prioritas) || item.prioritas < 0 || item.prioritas > 255) errors.push('Prioritas AArch64 harus 0–255.');
    if (typeof item.aktif !== 'boolean') errors.push('Status aktif AArch64 wajib boolean.');
    const key = `${item.kelas}:${item.tingkatAsal}:${item.tingkatTujuan}`;
    if (seen.has(key)) errors.push(`Entri vektor AArch64 duplikat: ${key}.`);
    seen.add(key);
  }
  return hasil(errors, { jumlahDiperiksa: daftar.length, arsitektur: 'aarch64', model: 'metadata-vector-table' });
}

export function urutkanMenurutPrioritas(kejadian) {
  if (!Array.isArray(kejadian)) throw new TypeError('Kejadian harus berupa array.');
  return [...kejadian].sort((a, b) => a.prioritas - b.prioritas || String(a.id).localeCompare(String(b.id)));
}

export function buatPengendaliInterupsi({ maksimumKedalaman = 4, awalAktif = false } = {}) {
  if (!Number.isInteger(maksimumKedalaman) || maksimumKedalaman < 1 || maksimumKedalaman > 32) throw new RangeError('Kedalaman bersarang harus 1–32.');
  let aktif = awalAktif;
  let kedalaman = 0;
  const tercatat = [];
  return {
    aktifkan() { aktif = true; return aktif; },
    nonaktifkan() { aktif = false; return aktif; },
    status() { return { aktif, kedalaman, maksimumKedalaman }; },
    mulai(item) {
      if (!aktif) return hasil(['Interupsi sedang dinonaktifkan.']);
      if (!item || typeof item.handler !== 'string') return hasil(['Metadata handler tidak tersedia.']);
      if (kedalaman >= maksimumKedalaman) return hasil(['Batas kedalaman interupsi bersarang tercapai.']);
      kedalaman++;
      tercatat.push(item.handler);
      return hasil([], { diterima: true, handler: item.handler, kedalaman });
    },
    selesai() {
      if (kedalaman === 0) return hasil(['Tidak ada interupsi yang sedang ditangani.']);
      const handler = tercatat.pop();
      kedalaman--;
      return hasil([], { handler, kedalaman });
    },
    kirimEoi(item) {
      if (!item || item.jenis !== 'interupsi-eksternal') return hasil(['EOI hanya berlaku untuk interupsi eksternal.']);
      if (item.wajibEoi !== true) return hasil([], { diperlukan: false });
      return hasil([], { diperlukan: true, dikirim: true, sumber: item.sumber, catatan: 'simulasi kebijakan EOI; belum mengirim perintah ke APIC/GIC' });
    }
  };
}
